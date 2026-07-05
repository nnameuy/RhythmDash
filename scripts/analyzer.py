"""
RhythmDash 音频分析脚本 v2
=======================
v2 改进：
  - demucs 4轨音源分离（drums/bass/vocals/other）
  - madmom RNN beat tracking（librosa 回退）
  - 5频段 + 频谱质心/rolloff/平坦度/峰度因子
  - 多维阈值分类替代竞争排名
  - 在分离轨上独立检测：drums→鼓点, vocals→人声, bass→hold_bass
"""

# ==== Windows OpenMP 冲突修复 ====
# torch 和 numpy/scipy 各带一份 libiomp5md.dll，同时加载会崩溃。
# 必须在 import torch / import librosa 之前设置。
import os as _os
_os.environ.setdefault("KMP_DUPLICATE_LIB_OK", "TRUE")

import librosa
import numpy as np
import json
import argparse
import os
import warnings
warnings.filterwarnings("ignore")

# ==== torchaudio + soundfile 兼容补丁 ====
# torchaudio 2.11+ 依赖 torchcodec + FFmpeg 保存 WAV，Windows 上常有 DLL 缺失。
# 用 soundfile 替代 torchaudio.save，避开 torchcodec 依赖链。
import torch as _torch
import torchaudio as _ta
import soundfile as _sf

_orig_ta_save = _ta.save

def _patched_ta_save(uri, src, sample_rate, **kwargs):
    """torchaudio.save 的 soundfile 回退"""
    import numpy as _np
    try:
        _orig_ta_save(uri, src, sample_rate, **kwargs)
    except Exception:
        # torchcodec 失败时回退到 soundfile
        tensor = src
        # 处理 demucs 输出 shape (batch, channels, samples) 或 (channels, samples)
        tensor = tensor.detach().cpu()
        if tensor.dim() == 3:
            tensor = tensor[0]  # 取 batch 中第一个
        audio = tensor.numpy().T.copy()  # (samples, channels)
        if audio.ndim == 1:
            audio = _np.expand_dims(audio, axis=1)
        _sf.write(str(uri), audio, sample_rate)

_ta.save = _patched_ta_save

# ============================================================
# 可选依赖
# ============================================================
_HAS_DEMUCS = False
_HAS_MADMOM = False

try:
    from demucs import separate
    _HAS_DEMUCS = True
except ImportError:
    print("[analyzer] demucs 未安装，使用 HPSS 回退方案")

try:
    # madmom 兼容 Python 3.10+ 修复
    # collections.MutableSequence 在 3.10 被移到了 collections.abc
    import collections
    if not hasattr(collections, 'MutableSequence'):
        import collections.abc
        collections.MutableSequence = collections.abc.MutableSequence
    from madmom.features.beats import RNNBeatProcessor, DBNBeatTrackingProcessor
    _HAS_MADMOM = True
    print("[analyzer] madmom 可用（RNN beat tracking）")
except Exception:
    _HAS_MADMOM = False
    print("[analyzer] madmom 不可用（Python 3.13 兼容性问题），使用 librosa 回退方案")

# ============================================================
# 常量
# ============================================================
N_FFT = 2048
HOP_LENGTH = 512

# 5频段定义（覆盖更精细的频率范围）
BAND_SUB      = (20, 80)        # 次低频：808/kick 尾音
BAND_LOW      = (80, 300)       # 低频：Kick/Snare 主体
BAND_LOW_MID  = (300, 1500)     # 低中频：人声基频 + Snare 脆响
BAND_HIGH_MID = (1500, 6000)    # 高中频：人声存在感 + Hi-hat 主体
BAND_HIGH     = (6000, None)    # 高频：Hi-hat 空气感/镲片

ALL_BANDS = {
    "sub":      BAND_SUB,
    "low":      BAND_LOW,
    "low_mid":  BAND_LOW_MID,
    "high_mid": BAND_HIGH_MID,
    "high":     BAND_HIGH,
}

# 难度阈值
DIFFICULTY_THRESHOLDS = {
    "BASIC":    0.70,
    "ADVANCED": 0.50,
    "EXPERT":   0.35,
    "MASTER":   0.20,
    "REMASTER": 0.00,
}

# ============================================================
# 工具函数
# ============================================================

def hz_to_bin(freq_hz, sr):
    return int(np.floor(freq_hz * (N_FFT / sr)))

def get_band_energy(S_mag, sr, band):
    low_hz, high_hz = band
    lo = hz_to_bin(low_hz, sr)
    hi = hz_to_bin(high_hz, sr) if high_hz is not None else S_mag.shape[0]
    lo = max(0, lo)
    hi = min(S_mag.shape[0], hi)
    return np.sum(S_mag[lo:hi, :], axis=0)

def ms_to_frame(time_ms, sr):
    return int(time_ms / 1000.0 * sr / HOP_LENGTH)

def frame_to_ms(frame_idx, sr):
    return int(frame_idx * HOP_LENGTH / sr * 1000)


def safe_norm(arr):
    m = arr.max()
    return arr / m if m > 0 else arr


def compute_timbral_features(S_mag, sr, frame_indices):
    """
    计算每个帧的音色特征向量。
    返回: centroid, rolloff, bandwidth, flatness, crest 的列表
    """
    freqs = librosa.fft_frequencies(sr=sr, n_fft=N_FFT)
    n_frames_total = S_mag.shape[1]

    results = {
        'centroid': [], 'rolloff': [], 'bandwidth': [],
        'flatness': [], 'crest': [],
    }

    for f in frame_indices:
        if f < 0 or f >= n_frames_total:
            for key in results:
                results[key].append(0.0)
            continue

        win_start = max(0, f - 2)
        win_end = min(n_frames_total, f + 3)
        spec = np.mean(S_mag[:, win_start:win_end], axis=1)
        power = spec ** 2
        total_power = power.sum()

        # Centroid
        if total_power > 0:
            centroid = np.sum(freqs[:len(spec)] * power) / total_power
        else:
            centroid = 0.0
        results['centroid'].append(float(centroid))

        # Rolloff (85%)
        if total_power > 0:
            cumsum = np.cumsum(power)
            rolloff_idx = np.searchsorted(cumsum, 0.85 * cumsum[-1])
            rolloff = freqs[min(rolloff_idx, len(freqs) - 1)]
        else:
            rolloff = 0.0
        results['rolloff'].append(float(rolloff))

        # Bandwidth
        if total_power > 0:
            delta = freqs[:len(spec)] - centroid
            bandwidth = np.sqrt(np.sum(delta ** 2 * power) / total_power)
        else:
            bandwidth = 0.0
        results['bandwidth'].append(float(bandwidth))

        # Flatness
        spec_nz = spec[spec > 1e-10]
        if len(spec_nz) > 1:
            geo_mean = np.exp(np.mean(np.log(spec_nz)))
            arith_mean = np.mean(spec_nz)
            flatness = geo_mean / arith_mean if arith_mean > 0 else 0.0
        else:
            flatness = 0.0
        results['flatness'].append(float(flatness))

        # Crest factor
        rms_val = np.sqrt(np.mean(power))
        peak_val = np.sqrt(np.max(power))
        crest = peak_val / rms_val if rms_val > 1e-10 else 0.0
        results['crest'].append(float(crest))

    return results


# ============================================================
# 音源分离
# ============================================================

def separate_sources(audio_path, sr_target=44100):
    """
    用 demucs 分离音源，或回退到 HPSS。
    返回: {"drums": y_drums, "bass": y_bass, "vocals": y_vocals, "other": y_other}
    """
    if _HAS_DEMUCS:
        print("[analyzer] 使用 demucs 分离音源（可能需要几分钟）...")
        import tempfile

        with tempfile.TemporaryDirectory() as tmpdir:
            # demucs 默认 4 轨分离（drums/bass/vocals/other）
            separate.main([
                "-o", tmpdir,
                audio_path
            ])
            # demucs 输出在 tmpdir/htdemucs/<song_name>/
            song_name = os.path.splitext(os.path.basename(audio_path))[0]
            out_dir = os.path.join(tmpdir, "htdemucs", song_name)
            if os.path.isdir(out_dir):
                drums, _ = librosa.load(os.path.join(out_dir, "drums.wav"), sr=sr_target)
                bass, _ = librosa.load(os.path.join(out_dir, "bass.wav"), sr=sr_target)
                vocals, _ = librosa.load(os.path.join(out_dir, "vocals.wav"), sr=sr_target)
                other, _ = librosa.load(os.path.join(out_dir, "other.wav"), sr=sr_target)
                print(f"[analyzer] demucs 分离完成")
                return {"drums": drums, "bass": bass, "vocals": vocals, "other": other}
            else:
                print("[analyzer] demucs 输出目录未找到，回退 HPSS")
    else:
        print("[analyzer] demucs 不可用，使用 HPSS 回退方案")

    # HPSS 回退
    y, sr = librosa.load(audio_path, sr=sr_target)
    y_harmonic, y_percussive = librosa.effects.hpss(y, margin=(1.5, 1.5))
    # HPSS 不能真正分离 drums/bass/vocals，但可以给鼓点分析提供 percussive 分量
    return {
        "drums": y_percussive,       # 打击乐分量 → "drums"
        "bass": np.zeros_like(y),    # HPSS 无法分离 bass
        "vocals": y_harmonic,        # 和声分量 → "vocals"/melody
        "other": np.zeros_like(y),
    }


# ============================================================
# Beat Tracking
# ============================================================

def detect_beats(y, sr):
    """madmom RNN beat tracking，回退 librosa"""
    if _HAS_MADMOM:
        try:
            print("[analyzer] 使用 madmom RNN beat tracking...")
            proc = DBNBeatTrackingProcessor(fps=100)
            beats = proc(RNNBeatProcessor()(y))
            beat_times_sec = beats  # madmom 返回秒为单位
            beat_frames = np.array([ms_to_frame(int(t * 1000), sr) for t in beat_times_sec])
            beat_frames = beat_frames[beat_frames < 0x7fffffff]  # 安全检查
            # 限制在有效帧范围内（madmom 可能在文件末尾产生额外帧）
            # 我们需要匹配 S_mag 的帧数
            return beat_frames.astype(int)
        except Exception as e:
            print(f"[analyzer] madmom 失败: {e}，回退 librosa")

    print("[analyzer] 使用 librosa beat tracking...")
    onset_env = librosa.onset.onset_strength(y=y, sr=sr)
    guide_bpm = float(librosa.feature.tempo(onset_envelope=onset_env, sr=sr,
                                               start_bpm=150, std_bpm=4)[0])
    _, beat_frames = librosa.beat.beat_track(
        y=y, sr=sr, start_bpm=guide_bpm, tightness=200
    )
    beat_frames = np.unique(beat_frames)
    return beat_frames


# ============================================================
# 鼓点分类器（多维阈值）
# ============================================================

def classify_drum_onset(band_vals, timbre, thresholds):
    """
    多维阈值鼓点分类器。
    - band_vals: 5频段归一化能量 dict
    - timbre: 音色特征 dict (centroid, rolloff, flatness, crest)
    - thresholds: 各维度自适应阈值
    返回: [(type, intensity), ...]
    """
    results = []

    centroid = timbre['centroid']
    rolloff = timbre['rolloff']
    flatness = timbre['flatness']
    crest = timbre['crest']

    sub = band_vals['sub']
    low = band_vals['low']
    low_mid = band_vals['low_mid']
    high_mid = band_vals['high_mid']
    high = band_vals['high']

    # === KICK 判定 ===
    # 特征：次低+低频能量高，中高频低，centroid < 300Hz，crest 中等
    kick_energy = (sub * 0.7 + low * 0.3)
    is_kick_freq = centroid < 500 and rolloff < 800
    is_low_dom = (sub + low) > (low_mid + high_mid + high) * 1.2

    if kick_energy > thresholds.get('kick', 0.10) and is_kick_freq and is_low_dom:
        intensity = min(1.0, kick_energy * 3.0)
        results.append(("onset_kick", intensity))

    # === SNARE 判定 ===
    # 特征：低频+低中频高，crest 高（冲击性强），centroid 500-3000Hz
    snare_energy = (low * 0.5 + low_mid * 0.5)
    is_snare_freq = 400 < centroid < 3500
    is_snare_crest = crest > 4.0
    has_mid_body = low_mid > thresholds.get('low_mid', 0.06)

    if snare_energy > thresholds.get('snare', 0.08) and is_snare_freq and is_snare_crest and has_mid_body:
        intensity = min(1.0, snare_energy * 2.5)
        results.append(("onset_snare", intensity))

    # === HI-HAT 判定 ===
    # 特征：高频能量高，flatness 高（噪声性），centroid > 4000Hz，crest 中等
    hihat_energy = (high_mid * 0.3 + high * 0.7)
    is_hihat_freq = centroid > 3500
    is_noise = flatness > 0.5
    is_hihat_band = high > thresholds.get('high', 0.04) or high_mid > thresholds.get('high_mid', 0.08)

    if hihat_energy > thresholds.get('hihat', 0.05) and is_hihat_freq and is_noise and is_hihat_band:
        intensity = min(1.0, hihat_energy * 3.0)
        results.append(("onset_hihat", intensity))

    # === CRASH 判定 ===
    # 全频段高能 + 极高 crest + 高频特别突出
    all_high = all([
        sub + low > thresholds.get('kick', 0.10) * 2,
        low_mid > thresholds.get('low_mid', 0.06) * 2,
        high_mid + high > thresholds.get('hihat', 0.05) * 3,
    ])
    if all_high and crest > 5.0 and flatness > 0.4:
        intensity = min(1.0, (sub + low + low_mid + high_mid + high) / 5.0 * 2.0)
        results.append(("onset_crash", intensity))

    return results


# ============================================================
# 人声/旋律检测
# ============================================================

def detect_vocal_holds(y_vocals, sr, beat_frames, entity_id_start):
    """
    在 vocals 轨（或和声分量）上检测持续人声/旋律。
    使用频谱平坦度（低=有音高）+ 能量连续性。
    """
    if y_vocals is None or len(y_vocals) == 0:
        return [], entity_id_start

    S = librosa.stft(y_vocals, n_fft=N_FFT, hop_length=HOP_LENGTH)
    S_mag = np.abs(S)
    n_frames = S_mag.shape[1]

    # 人声频段能量 (300-2000Hz 人声基频+泛音核心区)
    lo_bin = hz_to_bin(300, sr)
    hi_bin = hz_to_bin(2000, sr)
    vocal_energy = np.sum(S_mag[lo_bin:hi_bin, :], axis=0)
    vocal_norm = safe_norm(vocal_energy)

    # 频谱平坦度（低 = 有音高结构）
    flatness = np.zeros(n_frames)
    for i in range(n_frames):
        spec = S_mag[:, i]
        spec_nz = spec[spec > 1e-10]
        if len(spec_nz) > 1:
            flatness[i] = np.exp(np.mean(np.log(spec_nz))) / np.mean(spec_nz)
        else:
            flatness[i] = 1.0

    flatness_norm_inv = 1.0 - safe_norm(flatness)  # 反转：高=有音高

    # 综合人声得分
    vocal_score = vocal_norm * 0.4 + flatness_norm_inv * 0.6
    vocal_th = max(np.median(vocal_score) * 1.3, 0.12)

    # 检测连续段落（至少 2 拍）
    holds = []
    eid = entity_id_start
    in_vocal = False
    start_beat = None
    beat_frames_valid = beat_frames[beat_frames < n_frames]

    for i, bf in enumerate(beat_frames_valid):
        val = float(vocal_score[bf])
        if val > vocal_th:
            if not in_vocal:
                in_vocal = True
                start_beat = i
        else:
            if in_vocal and start_beat is not None:
                dur_beats = i - start_beat
                if dur_beats >= 2:
                    s_ms = frame_to_ms(beat_frames_valid[start_beat], sr)
                    e_ms = frame_to_ms(beat_frames_valid[i - 1], sr)
                    seg = vocal_score[beat_frames_valid[start_beat]:beat_frames_valid[i-1]+1]
                    avg_int = float(np.mean(seg)) if len(seg) > 0 else 0.5
                    holds.append({
                        "id": eid, "type": "hold_melody",
                        "time_ms": s_ms, "duration_ms": max(e_ms - s_ms, 200),
                        "intensity": round(avg_int, 3),
                    })
                    eid += 1
                in_vocal = False
                start_beat = None

    # 尾段
    if in_vocal and start_beat is not None:
        end_idx = len(beat_frames_valid) - 1
        dur_beats = end_idx - start_beat
        if dur_beats >= 2:
            s_ms = frame_to_ms(beat_frames_valid[start_beat], sr)
            e_ms = frame_to_ms(beat_frames_valid[end_idx], sr)
            seg = vocal_score[beat_frames_valid[start_beat]:beat_frames_valid[end_idx]+1]
            avg_int = float(np.mean(seg)) if len(seg) > 0 else 0.5
            holds.append({
                "id": eid, "type": "hold_melody",
                "time_ms": s_ms, "duration_ms": max(e_ms - s_ms, 200),
                "intensity": round(avg_int, 3),
            })
            eid += 1

    return holds, eid


def detect_bass_holds(y_bass, sr, beat_frames, entity_id_start):
    """在 bass 轨上检测持续低音"""
    if y_bass is None or len(y_bass) == 0:
        return [], entity_id_start

    S = librosa.stft(y_bass, n_fft=N_FFT, hop_length=HOP_LENGTH)
    S_mag = np.abs(S)
    n_frames = S_mag.shape[1]

    # 低频段能量
    bass_energy = get_band_energy(S_mag, sr, (20, 200))
    bass_norm = safe_norm(bass_energy)
    bass_th = max(np.median(bass_norm) * 1.0, 0.12)

    holds = []
    eid = entity_id_start
    in_bass = False
    start_beat = None
    beat_frames_valid = beat_frames[beat_frames < n_frames]

    for i, bf in enumerate(beat_frames_valid):
        val = float(np.mean(bass_norm[max(0, bf-1):min(n_frames, bf+2)]))
        if val > bass_th:
            if not in_bass:
                in_bass = True
                start_beat = i
        else:
            if in_bass and start_beat is not None:
                dur_beats = i - start_beat
                if dur_beats >= 2:
                    s_ms = frame_to_ms(beat_frames_valid[start_beat], sr)
                    e_ms = frame_to_ms(beat_frames_valid[i - 1], sr)
                    avg_int = float(np.mean(bass_norm[beat_frames_valid[start_beat]:beat_frames_valid[i-1]+1]))
                    holds.append({
                        "id": eid, "type": "hold_bass",
                        "time_ms": s_ms, "duration_ms": max(e_ms - s_ms, 200),
                        "intensity": round(avg_int, 3),
                    })
                    eid += 1
                in_bass = False
                start_beat = None

    if in_bass and start_beat is not None:
        end_idx = len(beat_frames_valid) - 1
        dur_beats = end_idx - start_beat
        if dur_beats >= 2:
            s_ms = frame_to_ms(beat_frames_valid[start_beat], sr)
            e_ms = frame_to_ms(beat_frames_valid[end_idx], sr)
            avg_int = float(np.mean(bass_norm[beat_frames_valid[start_beat]:beat_frames_valid[end_idx]+1]))
            holds.append({
                "id": eid, "type": "hold_bass",
                "time_ms": s_ms, "duration_ms": max(e_ms - s_ms, 200),
                "intensity": round(avg_int, 3),
            })
            eid += 1

    return holds, eid


# ============================================================
# 主提取管道
# ============================================================

def extract_entity_stream(sources, sr):
    """
    v2 管道:
      1. 在 drums 轨上做 beat tracking
      2. 在 drums 轨上计算 5 频段能量 + timbral features
      3. 多维阈值分类鼓点
      4. 在 vocals 轨上检测人声 hold
      5. 在 bass 轨上检测 bass hold
    """
    y_drums = sources.get("drums")
    y_bass = sources.get("bass")
    y_vocals = sources.get("vocals")

    if y_drums is None or len(y_drums) == 0:
        y_drums = sources.get("other", np.zeros(1000))

    # 1. Beat tracking
    beat_frames = detect_beats(y_drums, sr)
    S_drums = librosa.stft(y_drums, n_fft=N_FFT, hop_length=HOP_LENGTH)
    S_mag = np.abs(S_drums)
    n_frames = S_mag.shape[1]

    # 验证帧范围
    beat_frames = beat_frames[beat_frames < n_frames]
    if len(beat_frames) < 4:
        guide_bpm = 120
        beat_interval = int(60.0 / guide_bpm * sr / HOP_LENGTH)
        beat_frames = np.arange(0, n_frames, beat_interval)

    print(f"[analyzer] 检测到 {len(beat_frames)} 个节拍帧")

    # 2. 计算 5 频段能量
    band_energy_raw = {}
    for name, (lo, hi) in ALL_BANDS.items():
        band_energy_raw[name] = get_band_energy(S_mag, sr, (lo, hi))

    beat_band = {}
    for name in ALL_BANDS:
        vals = []
        for bf in beat_frames:
            ws = max(0, int(bf) - 1)
            we = min(n_frames, int(bf) + 2)
            vals.append(float(np.mean(band_energy_raw[name][ws:we])))
        beat_band[name] = safe_norm(np.array(vals))

    # 3. Timbral features
    timbre = compute_timbral_features(S_mag, sr, [int(f) for f in beat_frames])

    # 4. 自适应阈值
    thresholds = {}
    thresholds['kick'] = max(np.median(beat_band['sub'] + beat_band['low'] * 0.5) * 0.6, 0.08)
    thresholds['snare'] = max(np.median(beat_band['low'] + beat_band['low_mid'] * 0.5) * 0.5, 0.06)
    thresholds['hihat'] = max(np.median(beat_band['high']) * 0.4, 0.03)
    thresholds['low_mid'] = max(np.median(beat_band['low_mid']) * 0.5, 0.06)
    thresholds['high_mid'] = max(np.median(beat_band['high_mid']) * 0.4, 0.05)
    thresholds['high'] = max(np.median(beat_band['high']) * 0.35, 0.03)

    # 5. 分类每个节拍
    entities = []
    entity_id = 0

    for i, bf in enumerate(beat_frames):
        band_vals = {name: float(beat_band[name][i]) for name in ALL_BANDS}
        timbre_vals = {key: timbre[key][i] for key in timbre}

        types = classify_drum_onset(band_vals, timbre_vals, thresholds)
        time_ms = frame_to_ms(int(bf), sr)

        for etype, intensity in types:
            dur = {"onset_kick": 80, "onset_snare": 60,
                    "onset_hihat": 30, "onset_crash": 100}
            entities.append({
                "id": entity_id,
                "type": etype,
                "time_ms": time_ms,
                "duration_ms": dur.get(etype, 50),
                "intensity": round(float(intensity), 3),
            })
            entity_id += 1

    # 6. 自适应细分（仅在高能量区域）
    rms = librosa.feature.rms(y=y_drums, frame_length=N_FFT, hop_length=HOP_LENGTH)[0]
    rms_mean = float(np.mean(rms))
    for i in range(len(beat_frames) - 1):
        f0, f1 = int(beat_frames[i]), int(beat_frames[i + 1])
        if f1 <= f0 + 2:
            continue
        local_rms = float(np.mean(rms[max(0,f0):min(n_frames,f1)]))
        ratio = local_rms / rms_mean if rms_mean > 0 else 1.0

        # 8 分音符
        if ratio >= 1.2:
            mid_frame = (f0 + f1) // 2
            m_band = {}
            for name in ALL_BANDS:
                ws = max(0, mid_frame - 1)
                we = min(n_frames, mid_frame + 2)
                m_band[name] = float(np.mean(band_energy_raw[name][ws:we]))
            m_band_n = {k: v / (band_energy_raw[k].max() or 1) for k, v in m_band.items()}
            m_timbre = {k: compute_timbral_features(S_mag, sr, [mid_frame])[k][0] for k in timbre}
            types = classify_drum_onset(m_band_n, m_timbre, thresholds)
            for etype, intensity in types:
                dur = {"onset_kick": 80, "onset_snare": 60, "onset_hihat": 30, "onset_crash": 100}
                entities.append({
                    "id": entity_id, "type": etype,
                    "time_ms": frame_to_ms(mid_frame, sr),
                    "duration_ms": dur.get(etype, 50),
                    "intensity": round(float(intensity), 3),
                })
                entity_id += 1

    # 7. 检测 holds
    melody_holds, entity_id = detect_vocal_holds(y_vocals, sr, beat_frames, entity_id)
    entities.extend(melody_holds)
    bass_holds, entity_id = detect_bass_holds(y_bass, sr, beat_frames, entity_id)
    entities.extend(bass_holds)

    # 排序
    entities.sort(key=lambda e: (e["time_ms"], e["id"]))
    return entities


# ============================================================
# Macro 流（保留原有逻辑）
# ============================================================

def extract_macro_stream(y, sr):
    rms = librosa.feature.rms(y=y, frame_length=N_FFT, hop_length=HOP_LENGTH)[0]
    if rms.max() > 0:
        rms_norm = rms / rms.max()
    else:
        return []

    macro_id = 1000
    macros = []
    SILENCE_RMS = 0.02
    SILENCE_MIN_SEC = 0.5

    in_silence = False
    silence_start = 0
    for i in range(len(rms_norm)):
        if rms_norm[i] < SILENCE_RMS:
            if not in_silence:
                in_silence = True
                silence_start = i
        else:
            if in_silence:
                dur_sec = (i - silence_start) * HOP_LENGTH / sr
                if dur_sec >= SILENCE_MIN_SEC:
                    macros.append({
                        "id": macro_id, "type": "silence_gap",
                        "time_ms": frame_to_ms(silence_start, sr),
                        "duration_ms": int(dur_sec * 1000), "intensity": 0.0,
                    })
                    macro_id += 1
                in_silence = False

    macros.sort(key=lambda m: (m["time_ms"], m["id"]))
    return macros


# ============================================================
# BPM 检测
# ============================================================

def detect_bpm(y, sr):
    onset_env = librosa.onset.onset_strength(y=y, sr=sr)
    ac = np.correlate(onset_env, onset_env, mode="full")
    ac = ac[len(ac) // 2:]
    lag_times = np.arange(1, len(ac)) * HOP_LENGTH / sr
    with np.errstate(divide="ignore"):
        bpm_candidates = 60.0 / lag_times
    valid = (bpm_candidates >= 50) & (bpm_candidates <= 250)
    if valid.sum() > 0:
        global_bpm = float(bpm_candidates[valid][np.argmax(ac[1:][valid])])
    else:
        global_bpm = 120.0

    bpm_map = [{"time_ms": 0, "bpm": round(global_bpm, 1)}]
    return float(global_bpm), bpm_map


# ============================================================
# 难度过滤 & 主流程
# ============================================================

def filter_by_difficulty(entity_stream, threshold):
    if threshold == 0.0:
        filtered = entity_stream
    else:
        filtered = [e for e in entity_stream if e["intensity"] >= threshold]
    for i, e in enumerate(filtered):
        e["id"] = i
    return filtered


def fill_gaps_from_full_mix(entity_stream, y_full, sr, min_gap_ms=3000):
    """
    在实体流中查找长空档（>min_gap_ms），
    用全频段信号在这些空档中生成补充实体，避免地图长时间空白。
    返回合并后的实体流（按时间排序）。
    """
    if y_full is None or len(y_full) == 0:
        return entity_stream

    n_full_frames = len(y_full) // HOP_LENGTH

    # 找空档
    gaps = []
    prev_end_ms = 0
    for e in entity_stream:
        t = e["time_ms"]
        if t - prev_end_ms > min_gap_ms:
            gaps.append((prev_end_ms, t))
        prev_end_ms = max(prev_end_ms, t)

    if not gaps:
        return entity_stream

    print(f"[analyzer] 发现 {len(gaps)} 个长空档，用全频段补充...")

    # 全频段频谱
    S_full = librosa.stft(y_full, n_fft=N_FFT, hop_length=HOP_LENGTH)
    S_full_mag = np.abs(S_full)

    # 全频段能量包络
    full_energy = np.sum(S_full_mag, axis=0)
    full_energy_norm = safe_norm(full_energy)

    # 简单 onset 检测（峰值）
    from scipy import signal as scipy_signal
    onset_env = full_energy_norm.copy()
    onset_env[onset_env < 0.05] = 0
    peak_frames = scipy_signal.find_peaks(onset_env, distance=15, height=0.08)[0]

    filler_entities = []
    next_id = max((e["id"] for e in entity_stream), default=0) + 1

    for gap_start_ms, gap_end_ms in gaps:
        f0 = ms_to_frame(gap_start_ms, sr)
        f1 = min(ms_to_frame(gap_end_ms, sr), n_full_frames - 1)
        if f1 <= f0:
            continue

        # 取空档内的峰值
        gap_peaks = peak_frames[(peak_frames >= f0) & (peak_frames < f1)]
        # 限制数量：每 300ms 最多一个
        if len(gap_peaks) > (gap_end_ms - gap_start_ms) // 400:
            gap_peaks = gap_peaks[::2]

        for pf in gap_peaks:
            t_ms = frame_to_ms(int(pf), sr)
            intensity = float(full_energy_norm[pf])
            if intensity < 0.06:
                continue
            # 空档实体交替类型（snare/hihat，配合 isGroundType 天地交替）
            filler_entities.append({
                "id": next_id, "type": "onset_snare" if (next_id % 2 == 0) else "onset_hihat",
                "time_ms": t_ms, "duration_ms": 60,
                "intensity": round(intensity * 0.5, 3),
            })
            next_id += 1

    if filler_entities:
        print(f"[analyzer] 补充了 {len(filler_entities)} 个空档实体")
        entity_stream = entity_stream + filler_entities
        entity_stream.sort(key=lambda e: (e["time_ms"], e["id"]))
        # 重新分配 ID
        for i, e in enumerate(entity_stream):
            e["id"] = i

    return entity_stream


def audio_analyzer(audio_path, output_dir):
    print(f"[analyzer] 加载音频: {audio_path}")
    y_full, sr = librosa.load(audio_path, sr=None)
    duration_sec = float(librosa.get_duration(y=y_full, sr=sr))
    print(f"[analyzer] 时长: {duration_sec:.1f}s, 采样率: {sr}Hz")

    base_name = os.path.basename(audio_path)
    song_name = os.path.splitext(base_name)[0]

    # BPM
    print("[analyzer] 检测 BPM...")
    global_bpm, bpm_map = detect_bpm(y_full, sr)
    print(f"[analyzer] 全局 BPM: {global_bpm:.1f}")

    # 音源分离
    sources = separate_sources(audio_path, sr_target=sr)

    # 实体流提取
    print("[analyzer] 提取实体流...")
    entity_stream = extract_entity_stream(sources, sr)
    print(f"[analyzer] 检测到 {len(entity_stream)} 个实体事件")
    entity_stream = fill_gaps_from_full_mix(entity_stream, y_full, sr)

    # 统计分布
    type_counts = {}
    for e in entity_stream:
        t = e["type"]
        type_counts[t] = type_counts.get(t, 0) + 1
    for t, c in sorted(type_counts.items()):
        print(f"[analyzer]   {t}: {c}")

    # 宏观流
    print("[analyzer] 提取宏观流...")
    macro_stream = extract_macro_stream(y_full, sr)
    print(f"[analyzer] 检测到 {len(macro_stream)} 个宏观事件")

    # 输出
    os.makedirs(output_dir, exist_ok=True)
    for diff_name, threshold in DIFFICULTY_THRESHOLDS.items():
        filtered = filter_by_difficulty(entity_stream, threshold)
        contract = {
            "metadata": {
                "title": song_name,
                "duration_sec": duration_sec,
                "sample_rate": sr,
                "bpm_map": bpm_map,
            },
            "entity_stream": filtered,
            "macro_stream": macro_stream,
        }
        fname = f"{song_name}_{diff_name}_data.json"
        fpath = os.path.join(output_dir, fname)
        with open(fpath, "w", encoding="utf-8") as f:
            json.dump(contract, f, ensure_ascii=False, indent=2)
        print(f"[analyzer] OK {fname} ({len(filtered)} entities)")

    print("[analyzer] 完成！")


# ============================================================
# 入口
# ============================================================

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="RhythmDash 音频分析器 v2")
    parser.add_argument("--audio_name", default="Aorist.mp3",
                        help="音频文件名（位于 assets/audio/）")
    parser.add_argument("--audio_path", default=None,
                        help="或直接指定音频的绝对路径")
    args = parser.parse_args()

    BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if args.audio_path:
        audio_path = args.audio_path
    else:
        audio_path = os.path.join(BASE_DIR, "assets", "audio", args.audio_name)

    output_dir = os.path.join(BASE_DIR, "assets", "data")
    audio_analyzer(audio_path, output_dir)
