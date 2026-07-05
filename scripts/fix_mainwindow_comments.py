"""修复 MainWindow.cpp 中因编码损坏的中文注释"""
import os

PATH = r"c:\nnameuy's project\RhythmDash\src\MainWindow.cpp"

with open(PATH, "r", encoding="utf-8-sig") as f:
    text = f.read()

# 已知损坏的原始文本 → 正确文本
# 用 U+FFFD (�) 来匹配损坏位置
fixes = [
    # 第13行: 页面切换动画
    ("/* �������� */\n#include <QPropertyAnimation>",
     "/* 页面切换动画 */\n#include <QPropertyAnimation>"),

    # 第29行: 标题区
    ("/* ������ */\n\tQVBoxLayout* layout = new QVBoxLayout(page);",
     "/* 标题区 */\n\tQVBoxLayout* layout = new QVBoxLayout(page);"),

    # 第33行: 标题
    ("/* ���� */\n\tQLabel* title = new QLabel(\"RhythmDash\");",
     "/* 标题 */\n\tQLabel* title = new QLabel(\"RhythmDash\");"),

    # 第43行: 按钮区域
    ("/* ��ť���� */\n\tQVBoxLayout* btnlayout",
     "/* 按钮区域 */\n\tQVBoxLayout* btnlayout"),

    # 第73行: 开始游戏按钮
    ('makeButton("��ʼ��Ϸ", "#FF6B35")',
     'makeButton("开始游戏", "#FF6B35")'),

    # 第74行: 难度选择按钮
    ('makeButton("�Ѷ�ѡ��", "#00B4D8")',
     'makeButton("难度选择", "#00B4D8")'),

    # 第75行: 退出游戏按钮
    ('makeButton("�˳���Ϸ", "#444466")',
     'makeButton("退出游戏", "#444466")'),

    # 第80行: 添加按钮的signal与slot
    ("/* ���Ӱ�ť�� signal �� slot */",
     "/* 添加按钮的 signal 与 slot */"),

    # 第91行: version标签
    ("/* version��ǩ���ȷ�һ����˵(? */",
     "/* version标签，先放一个再说(? */"),

    # 第105行: 顶部导航栏
    ("/* �������� */\n\tQHBoxLayout* topbar",
     "/* 顶部导航栏 */\n\tQHBoxLayout* topbar"),

    # 第108行: 返回按钮
    ("/* ���ذ�ť */\n\tQPushButton* backBtn",
     "/* 返回按钮 */\n\tQPushButton* backBtn"),

    # 第109行: 返回
    ('backBtn = new QPushButton("����");',
     'backBtn = new QPushButton("返回");'),

    # 第122行: 难度选择标题
    ("/* �Ѷ�ѡ����� */\n\tQLabel* title",
     "/* 难度选择标题 */\n\tQLabel* title"),

    # 第123行: 选择难度
    ('QLabel* title = new QLabel("ѡ���Ѷ�");',
     'QLabel* title = new QLabel("选择难度");'),

    # 第132行: 难度选择方块
    ("/* �Ѷ�ѡ�񷽿� */",
     "/* 难度选择卡片 */"),

    # 第134行: 难度名称
    ("QString name; // �Ѷ�����",
     "QString name; // 难度名称"),

    # 第135行: 描述
    ("QString desc; // ����",
     "QString desc; // 描述"),

    # 第136行: 星标
    ("QString stars; // �Ǳ�",
     "QString stars; // 星标"),

    # 第138行: JSON路径
    ("QString dataFile; // JSON·��",
     "QString dataFile; // JSON路径"),

    # 第141行: Easy难度
    ('"��", "noteϡ�裬�ʺ���Ϥ����", "����", "#00B4D8", "easy.json"',
     '"简单", "note稀疏，适合熟悉玩法", "星星", "#00B4D8", "easy.json"'),

    # 第142行: Normal难度
    ('"��ͨ", "note���У���׼��Ϸ����", "����", "#FFD166", "normal.json"',
     '"普通", "note适中，标准游戏体验", "星星星星", "#FFD166", "normal.json"'),

    # 第143行: Hard难度
    ('"����", "note�ܼ�����ս��ļ���", "����", "#FF6B35", "hard.json"',
     '"困难", "note密集，挑战你的极限", "星星星星星", "#FF6B35", "hard.json"'),

    # 第149行: card按钮
    ("/* card��ť */",
     "/* card按钮 */"),

    # 第167行: card内部布局
    ("/* card��ť���ڲ����� */",
     "/* card按钮的内部布局 */"),

    # 第171行: 星标和难度名
    ("/* �Ǳ����Ѷ��� */",
     "/* 星标和难度名 */"),

    # 第188行: TODO
    ("// TODO: �� diff.dataFile ���� GameScene",
     "// TODO: 用 diff.dataFile 加载 GameScene"),

    # 第190行: 切换到游戏页面
    ("switchPage(2); // �е���Ϸҳ��",
     "switchPage(2); // 切换到游戏页面"),

    # -- switchPage 函数 --
    # 第203行: 如果当前页为空
    ("/* �����ǰҳΪ�� */",
     "/* 如果当前页为空 */"),

    # 第209行: 淡去当前页面
    ("/* ��ȥ��ǰҳ�� */",
     "/* 淡去当前页面 */"),

    # 第220行: 新页面淡入动画
    ("/* ��ҳ�浭�붯�� */",
     "/* 新页面淡入动画 */"),

    # 第228行: 完成后清除特效
    ("/* ��ɺ������Ч */",
     "/* 完成后清除特效 */"),

    # 第233行: 开始播放动画
    ("/* ��ʼ���Ŷ��� */",
     "/* 开始播放动画 */"),

    # -- setupUI --
    # 第240行: 菜单系统
    ("/* �˵�ϵͳ */",
     "/* 菜单系统 */"),

    # 第242行: 主菜单
    ("createMainMenu(); // ���˵�",
     "createMainMenu(); // 主菜单"),

    # 第243行: 难度选择
    ("createDiffMenu(); // �Ѷ�ѡ��",
     "createDiffMenu(); // 难度选择"),

    # 第246行: 默认显示第0页
    ("setCurrentIndex(0); // Ĭ����ʾ��0ҳ",
     "setCurrentIndex(0); // 默认显示第0页"),

    # 第248行: 初始化场景
    ("/* ��ʼ������ */",
     "/* 初始化场景 */"),

    # 第250行: 初始化视野
    ("/* ��ʼ����Ұ */",
     "/* 初始化视野 */"),

    # 第257行: 游戏画面
    ("page2 = m_view; // ��Ϸ����",
     "page2 = m_view; // 游戏画面"),

    # 第261行: 初始化暂停菜单
    ("/* ��ʼ����ͣ��� */",
     "/* 初始化暂停菜单 */"),

    # 第271行: 游戏开始时再开始计时
    ("/* ������ʱ������ʼ��ʱ */",
     "/* 游戏开始时再开始计时 */"),
]

count = 0
for old, new in fixes:
    if old in text:
        text = text.replace(old, new)
        count += 1
    else:
        print(f"NOT FOUND (skip): {old[:50]}...")

with open(PATH, "w", encoding="utf-8-sig", newline="\r\n") as f:
    f.write(text)

print(f"\nFixed: {count}/{len(fixes)}")
