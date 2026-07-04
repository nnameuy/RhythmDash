"""
直接生成 RhythmDash 进展报告 PPT（5 部分，简洁风格）。
"""
from pptx import Presentation
from pptx.util import Inches, Pt, Emu
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN
import os

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTPUT = os.path.join(BASE, "RhythmDash_进展报告_v2.pptx")
VIZ = os.path.join(BASE, "assets", "debug", "Aorist_viz.png")

prs = Presentation()
prs.slide_width = Inches(13.333)
prs.slide_height = Inches(7.5)

# 配色
BG_DARK = RGBColor(0x1A, 0x1A, 0x2E)
BG_CARD = RGBColor(0x25, 0x25, 0x40)
ACCENT = RGBColor(0xFF, 0x6B, 0x35)   # 橙红
WHITE = RGBColor(0xFF, 0xFF, 0xFF)
GRAY = RGBColor(0xAA, 0xAA, 0xAA)
GREEN = RGBColor(0x06, 0xD6, 0xA0)
BLUE = RGBColor(0x00, 0xB4, 0xD8)

def add_bg(slide, color=BG_DARK):
    """添加纯色背景"""
    bg = slide.background
    fill = bg.fill
    fill.solid()
    fill.fore_color.rgb = color

def add_title(slide, text, top=Inches(0.5), left=Inches(1)):
    """添加大标题"""
    txBox = slide.shapes.add_textbox(left, top, Inches(11), Inches(0.8))
    tf = txBox.text_frame
    p = tf.paragraphs[0]
    p.text = text
    p.font.size = Pt(36)
    p.font.bold = True
    p.font.color.rgb = WHITE
    return txBox

def add_subtitle(slide, text, top, left=Inches(1)):
    """添加副标题"""
    txBox = slide.shapes.add_textbox(left, top, Inches(11), Inches(0.5))
    tf = txBox.text_frame
    p = tf.paragraphs[0]
    p.text = text
    p.font.size = Pt(18)
    p.font.color.rgb = GRAY
    return txBox

def add_card(slide, left, top, width, height, title, body, title_color=ACCENT):
    """添加卡片"""
    shape = slide.shapes.add_shape(
        1, left, top, width, height  # 1 = 矩形
    )
    shape.fill.solid()
    shape.fill.fore_color.rgb = BG_CARD
    shape.line.fill.background()
    # 圆角效果
    shape.shadow.inherit = False

    tf = shape.text_frame
    tf.word_wrap = True
    tf.margin_left = Inches(0.3)
    tf.margin_right = Inches(0.3)
    tf.margin_top = Inches(0.2)

    p = tf.paragraphs[0]
    p.text = title
    p.font.size = Pt(20)
    p.font.bold = True
    p.font.color.rgb = title_color

    p2 = tf.add_paragraph()
    p2.text = body
    p2.font.size = Pt(14)
    p2.font.color.rgb = GRAY
    p2.space_before = Pt(8)
    return shape

def add_bullet_list(slide, left, top, items, fontSize=Pt(16)):
    """添加项目符号列表"""
    txBox = slide.shapes.add_textbox(left, top, Inches(11), Inches(5))
    tf = txBox.text_frame
    tf.word_wrap = True
    for i, item in enumerate(items):
        if i == 0:
            p = tf.paragraphs[0]
        else:
            p = tf.add_paragraph()
        p.text = "  " + item
        p.font.size = fontSize
        p.font.color.rgb = WHITE
        p.space_after = Pt(10)
    return txBox

# ============================================================
# Slide 1: 封面
# ============================================================
slide1 = prs.slides.add_slide(prs.slide_layouts[6])  # blank
add_bg(slide1)

add_title(slide1, "RhythmDash", top=Inches(2.0))
add_subtitle(slide1, "节奏跑酷游戏 · 项目进展报告", top=Inches(2.7))

# 底部信息
txBox = slide1.shapes.add_textbox(Inches(1), Inches(4.5), Inches(11), Inches(1))
tf = txBox.text_frame
p = tf.paragraphs[0]
p.text = "赛道：生活游戏  |  阶段一汇报  |  nnameuy"
p.font.size = Pt(16)
p.font.color.rgb = GRAY

# 底部装饰线
line = slide1.shapes.add_shape(
    1, Inches(1), Inches(6.5), Inches(11), Inches(0.05)
)
line.fill.solid()
line.fill.fore_color.rgb = ACCENT
line.line.fill.background()

# ============================================================
# Slide 2: 已实现功能演示
# ============================================================
slide2 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide2)
add_title(slide2, "一、已实现功能")

# 左侧卡片
add_card(slide2, Inches(0.8), Inches(1.8), Inches(5.2), Inches(3.2),
    "音频分析脚本",
    "输入 MP3 文件，自动生成游戏关卡数据\n\n"
    "  自动检测歌曲 BPM（每分钟节拍数）\n"
    "  识别 6 种音乐事件（底鼓、军鼓等）\n"
    "  输出 5 个难度档位（入门→大师）\n"
    "  生成可视化调试图表",
    ACCENT)

# 右侧卡片
add_card(slide2, Inches(6.5), Inches(1.8), Inches(5.2), Inches(3.2),
    "项目文档体系",
    "需求文档 · 技术规范\n设计规范 · 执行步骤\n数据交换格式定义\n每日开发日志",
    BLUE)

# 底部提醒
add_subtitle(slide2, "右图：可视化调试工具输出 → 四合一图表，直观检查分析结果是否准确", top=Inches(5.5))

# ============================================================
# Slide 3: 功能截图
# ============================================================
slide3 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide3)
add_title(slide3, "一、功能演示截图")

if os.path.exists(VIZ):
    slide3.shapes.add_picture(VIZ, Inches(0.8), Inches(1.8), Inches(11.5), Inches(5.2))
else:
    add_subtitle(slide3, "（截图文件未找到，请运行 python scripts/visualize.py 生成）", top=Inches(3))

# ============================================================
# Slide 4: 正在开发中的功能
# ============================================================
slide4 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide4)
add_title(slide4, "二、正在开发中的功能")

# 分两列
items_in_progress = [
    ("已完成", [
        "音频分析：BPM 检测、实体提取、难度分级",
        "JSON 关卡数据：5 档难度独立输出",
        "可视化工具：四合一调试图表",
        "项目文档：需求、设计、技术规范",
    ], GREEN),
    ("进行中 / 待开发", [
        "C++ Qt 游戏框架搭建",
        "读取 JSON → 游戏画面渲染",
        "玩家操作：上下移动躲避障碍",
        "碰撞检测：判断是否被击中",
        "菜单系统 / 分数统计 / 画面特效",
    ], ACCENT),
]

for col_idx, (header, items, color) in enumerate(items_in_progress):
    left = Inches(0.8) + Inches(5.8) * col_idx
    add_card(slide4, left, Inches(1.8), Inches(5.2), Inches(3.0), header, "", color)
    add_bullet_list(slide4, left + Inches(0.2), Inches(2.3), items, Pt(15))

# ============================================================
# Slide 5: 类设计描述
# ============================================================
slide5 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide5)
add_title(slide5, "三、类设计描述")

# Python 模块
add_card(slide5, Inches(0.8), Inches(1.8), Inches(5.2), Inches(4.5),
    "Python 端（已完成）",
    "analyzer.py — 核心分析\n"
    "  detect_bpm()           BPM 检测\n"
    "  extract_entity_stream() 实体提取\n"
    "  extract_macro_stream()  氛围事件\n"
    "  classify_beat_competitive() 节奏分类\n\n"
    "visualize.py — 可视化调试\n"
    "  plot_visualization()    图表生成",
    GREEN)

# C++ 规划
add_card(slide5, Inches(6.5), Inches(1.8), Inches(5.2), Inches(4.5),
    "C++ 端（规划中）",
    "MainWindow  — 游戏窗口\n"
    "GameScene   — 场景管理\n"
    "JsonLoader  — 关卡文件读取\n"
    "GameEntity  — 障碍物与图形\n"
    "Player      — 玩家控制\n\n"
    "两端通过 JSON 文件交换数据\n"
    "Python 负责分析，C++ 负责渲染",
    BLUE)

# ============================================================
# Slide 6: 设计调整
# ============================================================
slide6 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide6)
add_title(slide6, "四、实际开发与设计文档的调整")

items_diff = [
    "频段范围：原设计存在频谱盲区，实际调整了低/中/高频段的分界线，覆盖更全面",
    "BPM 检测：原计划用简单算法，实际发现误差过大（132.5 vs 实际 200），改用更精确的自相关算法",
    "实体提取：原设计让三个频段各自独立判断，导致'每一拍所有事件同时触发'，重新设计为竞争模式",
    "旋律检测：原计划用音高追踪，在电子音乐中效果很差，实际改用和声分量能量检测替代",
]
add_bullet_list(slide6, Inches(1), Inches(1.8), items_diff, Pt(18))

# 底部说明
add_subtitle(slide6, "以上调整均在开发过程中根据实际测试结果优化，设计文档已同步更新", top=Inches(5.8))

# ============================================================
# Slide 7: 赛道定位
# ============================================================
slide7 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide7)
add_title(slide7, "五、赛道：生活游戏")

add_card(slide7, Inches(0.8), Inches(2.0), Inches(11.2), Inches(4.0),
    "为什么选择生活游戏？",
    "RhythmDash 的目标不是做一个硬核音游，而是让音乐变成可以'玩'的体验。\n\n"
    "核心理念：\n"
    "  你喜欢的任何歌曲，拖进去，就能跑起来。\n"
    "  不需要手工编排关卡，不需要音乐专业知识。\n"
    "  算法自动分析节奏，把鼓点变成障碍，把旋律变成路径。\n\n"
    "与生活游戏的关系：\n"
    "  降低创作门槛 → 从'消费音乐'到'与音乐互动'\n"
    "  个性化体验 → 每个人的关卡由自己选的歌决定\n"
    "  极简几何风格 → 无需复杂美术，专注玩法本身",
    ACCENT)

# ============================================================
# Slide 8: 结束页
# ============================================================
slide8 = prs.slides.add_slide(prs.slide_layouts[6])
add_bg(slide8)
add_title(slide8, "感谢聆听", top=Inches(2.5))
add_subtitle(slide8, "RhythmDash — 把你的音乐变成赛道", top=Inches(3.3))
add_subtitle(slide8, "nnameuy", top=Inches(5.0))

line = slide8.shapes.add_shape(
    1, Inches(4), Inches(4.2), Inches(5), Inches(0.05)
)
line.fill.solid()
line.fill.fore_color.rgb = ACCENT
line.line.fill.background()

# ===== 保存 =====
prs.save(OUTPUT)
print(f"PPT 已保存: {OUTPUT}")
print(f"共 {len(prs.slides)} 页")
