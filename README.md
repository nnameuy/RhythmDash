# RhythmDash

RhythmDash 是一款受 Geometry Dash 启发的跑酷游戏。**上传一首 MP3，自动生成可玩的关卡**。
- 作者：助教分配21队
- 成员：胡天泽、郑皓夫、于俊龙

---

## 特性

- **自动关卡生成** — Python 脚本分析MP3音频，提取节奏特征，输出JSON关卡数据。
- **五种难度** — BASIC / ADVANCED / EXPERT / MASTER / Re:MASTER。
- **双操作模式** — 上下移动躲避障碍物 + 按键K击打粒子。
- **像素美术风格** — 极简像素几何风格。

---

## 技术栈

| 模块   | 语言       | 依赖                                             |
| ---- | -------- | ---------------------------------------------- |
| 音频分析 | Python 3 | librosa, NumPy, SciPy, torchaudio              |
| 游戏引擎 | C++17    | Qt 6.x (Widgets + Multimedia)                  |
| 关卡数据 | JSON     | 遵循 [Data Contract](scripts/Data%20Contract.md) |

---

## 构建

### 前置依赖

- **Python 3.10+** + `pip install -r scripts/requirements.txt`
- **Qt 6.5+** (MSVC 2022 64-bit)
- **CMake 3.20+**
- **Visual Studio 2022** (Windows) 或 GCC/Clang (Linux)

### 编译步骤

```bash
# 配置
cmake -B out/build/debug -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"

# 编译
cmake --build out/build/debug

# 运行
out/build/debug/RhythmDash.exe
```

> Windows 可运行 `scripts/cmake_build.bat`

---

## 使用说明

### 生成关卡

1. 运行游戏，进入主菜单。
2. 点击 **Import Song**，选择 .mp3 文件
3. 等待 Python 分析完成，约 10–30 秒。
4. 分析完成后，五档难度的关卡自动出现在歌单中。

### 游玩操作

- `W` / `↑` — 向上移动
- `S` / `↓` — 向下移动
- `K` — 击打宝石
- `Esc` — 暂停

---

## 目录结构

```
RhythmDash/
├── src/                    # C++ 源码（Qt 游戏引擎）
├── scripts/                # Python 脚本
│   ├── analyzer.py         #   音频分析
│   ├── play_debug.py       #   可视化回放（仅作调试）
│   ├── visualize.py        #   特征可视化（仅作调试）
│   └── Data Contract.md    #   JSON 数据格式规范
├── assets/
│   ├── fonts/              # 像素字体 (Press Start 2P)
│   ├── data/               # 生成的关卡 JSON（不上传）
│   └── debug/              # 调试可视化输出（不上传）
├── docs/                   # 设计文档
├── CMakeLists.txt          # CMake 构建配置
└── README.md
```

---

## 截图

![主菜单](assets/screenshots/menu.png)

![游戏中](assets/screenshots/game.png)

![结算画面](assets/screenshots/result.png)
