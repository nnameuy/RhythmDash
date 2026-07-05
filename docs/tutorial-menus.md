# Qt 菜单系统详解

本教程独立于主教程，专门深入讲解 Qt 菜单系统的设计与实现。读完你会知道怎么做出一个完整的多页面菜单。

---

## 目录

1. 菜单系统是什么
2. 方案选型：QStackedWidget vs QMenuBar vs 自定义
3. QStackedWidget 详解
4. 布局管理：别再用 setGeometry 手调坐标了
5. 主菜单页面实战
6. 难度选择页面
7. 暂停菜单（覆盖层）
8. 样式表进阶：让菜单好看
9. 页面切换动画
10. 与游戏场景的集成
11. 完整代码汇总
12. 常见问题

---

## 1. 菜单系统是什么

一个游戏通常有多个"页面"：

```
启动 → [主菜单] → [难度选择] → [游戏画面]
                    ↘ [暂停菜单]（浮在游戏画面上）
                    ↘ [结算画面]
```

菜单系统的任务就是**管理这些页面之间的切换**。你要做的事情：

1. 设计每个页面的外观（按钮、文字、背景）
2. 处理按钮点击 → 跳到另一个页面
3. 管理页面之间的数据传递（比如选了哪个难度）

---

## 2. 方案选型

Qt 里有三种常见做法：

| 方案                   | 原理                 | 适合场景      |
| -------------------- | ------------------ | --------- |
| **QStackedWidget**   | 一堆页面叠在一起，只显示一个     | 全屏切换的主菜单  |
| **QMenuBar**         | 窗口顶部的下拉菜单栏         | 编辑器/工具类软件 |
| **手写 show()/hide()** | 每个页面独立 widget，手动显隐 | 灵活但需要自己管理 |

**RhythmDash 推荐 QStackedWidget**。原因：

- 页面之间完全独立，不会互相干扰
- 切换只需一行 `setCurrentIndex()`
- Qt 自动管理哪个页面获得键盘焦点
- 可以加切换动画

---

## 3. QStackedWidget 详解

### 3.1 概念类比

```
┌─────────────────────┐
│  QStackedWidget     │  ← 像一个"名片盒"
│                     │
│  ┌───────────────┐  │
│  │  第 0 页：主菜单 │  │  ← 当前显示的这页
│  ├───────────────┤  │
│  │  第 1 页：难度   │  │  ← 藏在下面，不可见
│  ├───────────────┤  │
│  │  第 2 页：游戏   │  │  ← 藏在下面，不可见
│  └───────────────┘  │
└─────────────────────┘
```

一次只有一页在上面。切换页面就像翻名片——把目标那张抽到最上面。

### 3.2 基本用法

> 📁 `MainWindow.cpp` — `setupUI()` 函数中

```cpp
#include <QStackedWidget>

// 1. 创建盒子
QStackedWidget *stack = new QStackedWidget;

// 2. 往盒子里塞页面
QWidget *page0 = new QWidget;  // 主菜单页面（后面会美化它）
QWidget *page1 = new QWidget;  // 难度选择页面
QWidget *page2 = new QWidget;  // 游戏画面

stack->addWidget(page0);  // index = 0
stack->addWidget(page1);  // index = 1
stack->addWidget(page2);  // index = 2

// 3. 显示第 0 页
stack->setCurrentIndex(0);

// 4. 把盒子设为主窗口的中央区域
setCentralWidget(stack);
```

### 3.3 三个常用 API

```cpp
stack->setCurrentIndex(2);        // 切到第 2 页（按编号）
stack->setCurrentWidget(page1);   // 切到指定页面（按指针）
int now = stack->currentIndex();  // 当前是哪一页
```

### 3.4 QStackedWidget 和 QStackedLayout

这俩是同一回事。`QStackedWidget` 其实就是内置了 `QStackedLayout` 的 `QWidget`，用起来更方便，不需要手动设 layout。

---

## 4. 布局管理

### 4.1 为什么不要用 setGeometry

教程第 10 章的示例代码用了 `setGeometry(360, 300, 240, 60)` 来定位按钮。这在**原型阶段**可以，但问题很大：

- 窗口缩放后按钮就歪了
- 每改一次尺寸就要重新算坐标
- 添加新按钮要手动避免重叠

正确做法：用**布局管理器（Layout）**。

### 4.2 三种核心布局

```
QVBoxLayout（垂直）         QHBoxLayout（水平）        QGridLayout（网格）
┌────────────┐             ┌───┬───┬───┐            ┌───┬───┬───┐
│  [按钮A]    │             │ A │ B │ C │            │ A │ B │ C │
│  [按钮B]    │             └───┴───┴───┘            ├───┼───┼───┤
│  [按钮C]    │                                      │ D │ E │ F │
└────────────┘                                      └───┴───┴───┘
```

### 4.3 组合使用

单一布局不够时，把布局**嵌套**起来：

> 📁 这部分是布局原理示范，不需要写入项目。理解后直接看第 5 节的实战代码。

```cpp
// 页面结构：
// ┌──────────────────────────────┐
// │     标题（居中，顶部）         │  ← 靠上
// ├──────────────────────────────┤
// │                              │
// │      [开始游戏]               │  ← 居中
// │      [难度选择]               │
// │      [退出]                   │
// │                              │
// ├──────────────────────────────┤
// │  v1.0.0      RhythmDash      │  ← 靠下
// └──────────────────────────────┘

QWidget *page = new QWidget;
QVBoxLayout *mainLayout = new QVBoxLayout(page);  // 主布局：垂直

// 顶部：标题
QLabel *title = new QLabel("RhythmDash");
title->setAlignment(Qt::AlignCenter);
mainLayout->addWidget(title);

// 中部：三个按钮（用 stretch 撑开上下空间）
mainLayout->addStretch(1);  // 弹簧，占据多余空间

// 按钮区域用水平布局居中
QHBoxLayout *btnRow = new QHBoxLayout;
btnRow->addStretch(1);
QVBoxLayout *btnCol = new QVBoxLayout;  // 按钮竖着排
QPushButton *startBtn = new QPushButton("开始游戏");
QPushButton *diffBtn   = new QPushButton("难度选择");
QPushButton *quitBtn   = new QPushButton("退出");
btnCol->addWidget(startBtn);
btnCol->addWidget(diffBtn);
btnCol->addWidget(quitBtn);
btnRow->addLayout(btnCol);
btnRow->addStretch(1);

mainLayout->addLayout(btnRow);
mainLayout->addStretch(1);

// 底部：版本信息
QLabel *version = new QLabel("v1.0.0");
version->setAlignment(Qt::AlignCenter);
mainLayout->addWidget(version);
```

### 4.4 addStretch 是什么

```cpp
layout->addStretch(1);
```

`addStretch` 相当于塞一根**弹簧**进去。弹簧会撑开它所在位置的所有空闲空间。

```
没有弹簧：
┌────────────┐
│ [按钮A]     │
│ [按钮B]     │
│ [按钮C]     │
│            │  ← 空白全部挤到下面
│            │
└────────────┘

有弹簧(stretch)：
┌────────────┐
│            │  ← 弹簧撑开
│ [按钮A]     │
│ [按钮B]     │  ← 按钮组居中
│ [按钮C]     │
│            │  ← 弹簧撑开
└────────────┘
```

弹簧的参数是**拉伸因子**。`addStretch(2)` 比 `addStretch(1)` 多占一倍空间。

### 4.5 setSizePolicy —— 控件怎么伸缩

```cpp
button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
//                      水平：固定大小        垂直：固定大小

button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
//                      水平：尽量撑满        垂直：固定大小
```

常用组合：

| 场景        | 水平        | 垂直        |
| --------- | --------- | --------- |
| 按钮（固定大小）  | Fixed     | Fixed     |
| 输入框（水平撑满） | Expanding | Fixed     |
| 画布（全部撑满）  | Expanding | Expanding |

---

## 5. 主菜单页面实战

### 5.1 完整实现

> 📁 `MainWindow.h` — 在 `private` 区域声明：
> 
> ```cpp
> QWidget* createMainMenu();
> ```
> 
> 📁 `MainWindow.cpp` — 实现以下函数（写成 MainWindow 的成员函数）：

```cpp
// MainWindow::createMainMenu()
QWidget* MainWindow::createMainMenu()
{
    QWidget *page = new QWidget;
    page->setStyleSheet("background-color: #1a1a2e;");

    // === 主布局 ===
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);  // 去掉边距

    // === 标题 ===
    QLabel *title = new QLabel("RhythmDash");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 64px;"
        "font-weight: bold;"
        "color: #FF6B35;"
        "padding-top: 80px;"
    );
    layout->addWidget(title);

    // === 副标题 ===
    QLabel *subtitle = new QLabel("节奏跑酷");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("font-size: 24px; color: #8888AA; margin-bottom: 40px;");
    layout->addWidget(subtitle);

    layout->addStretch(1);

    // === 按钮组 ===
    QVBoxLayout *btnLayout = new QVBoxLayout;
    btnLayout->setAlignment(Qt::AlignCenter);
    btnLayout->setSpacing(20);  // 按钮之间的间距

    auto makeButton = [](const QString &text, const QString &color) {
        QPushButton *btn = new QPushButton(text);
        btn->setFixedSize(280, 60);
        btn->setCursor(Qt::PointingHandCursor);  // 鼠标移上去变成手指
        btn->setStyleSheet(QString(
            "QPushButton {"
            "  background-color: %1;"
            "  color: white;"
            "  font-size: 22px;"
            "  font-weight: bold;"
            "  border: none;"
            "  border-radius: 10px;"
            "}"
            "QPushButton:hover {"
            "  background-color: %1;"
            "  opacity: 0.85;"
            "}"
            "QPushButton:pressed {"
            "  background-color: %1;"
            "  opacity: 0.7;"
            "}"
        ).arg(color));
        return btn;
    };

    QPushButton *startBtn  = makeButton("开始游戏", "#FF6B35");
    QPushButton *diffBtn   = makeButton("难度选择", "#00B4D8");
    QPushButton *quitBtn   = makeButton("退出游戏", "#444466");

    // 按钮点击 → 切页面
    QObject::connect(startBtn, &QPushButton::clicked, [this]() {
        m_stack->setCurrentIndex(1);  // 切到难度选择页
    });
    QObject::connect(diffBtn, &QPushButton::clicked, [this]() {
        m_stack->setCurrentIndex(1);  // 也切到难度选择页
    });
    QObject::connect(quitBtn, &QPushButton::clicked, []() {
        QApplication::quit();
    });

    btnLayout->addWidget(startBtn, 0, Qt::AlignCenter);
    btnLayout->addWidget(diffBtn, 0, Qt::AlignCenter);
    btnLayout->addWidget(quitBtn, 0, Qt::AlignCenter);

    layout->addLayout(btnLayout);
    layout->addStretch(2);

    // === 底部版本号 ===
    QLabel *version = new QLabel("v0.1.0");
    version->setAlignment(Qt::AlignCenter);
    version->setStyleSheet("color: #555577; font-size: 14px; padding-bottom: 20px;");
    layout->addWidget(version);

    return page;
}
```

### 5.2 关键细节解释

**setContentsMargins(0,0,0,0)**
去掉布局和页面边缘之间的默认间距，让背景色铺满整个页面。

**setSpacing(20)**
按钮之间的垂直间距设为 20 像素。默认间距比较小，按钮挤在一起不好看。

**setCursor(Qt::PointingHandCursor)**
鼠标移到按钮上时，光标变成手指形状。这是游戏和网页的惯例，暗示"可点击"。

**setFixedSize(280, 60)**
把按钮锁死在 280×60 像素。如果不设这个，按钮会被布局自动拉伸成各种奇怪形状。

### 5.3 页面效果预览

```
┌──────────────────────────────┐
│                              │
│        RhythmDash            │  ← 64px 大标题，橙红色
│         节奏跑酷              │  ← 24px 副标题，灰紫色
│                              │
│       ┌──────────┐           │
│       │ 开始游戏  │           │  ← 280×60，橙红底白字
│       └──────────┘           │
│       ┌──────────┐           │
│       │ 难度选择  │           │  ← 280×60，亮蓝底白字
│       └──────────┘           │
│       ┌──────────┐           │
│       │ 退出游戏  │           │  ← 280×60，深灰底白字
│       └──────────┘           │
│                              │
│          v0.1.0              │  ← 底部版本号
└──────────────────────────────┘
```

---

## 6. 难度选择页面

### 6.1 页面设计

```
┌──────────────────────────────┐
│     ← 返回      选择难度       │  ← 顶部导航栏
├──────────────────────────────┤
│                              │
│   ┌──────────────────────┐   │
│   │  ★☆☆ 简单             │   │  ← 大卡片，点击选择
│   │  节奏稀疏，适合熟悉操作  │   │
│   └──────────────────────┘   │
│   ┌──────────────────────┐   │
│   │  ★★☆ 普通             │   │
│   │  节奏适中，标准体验     │   │
│   └──────────────────────┘   │
│   ┌──────────────────────┐   │
│   │  ★★★ 困难             │   │
│   │  节奏密集，挑战极限     │   │
│   └──────────────────────┘   │
│                              │
└──────────────────────────────┘
```

### 6.2 代码

> 📁 `MainWindow.h` — 在 `private` 区域声明：
> 
> ```cpp
> QWidget* createDifficultyMenu();
> ```
> 
> 📁 `MainWindow.cpp` — 实现以下函数：

```cpp
// MainWindow::createDifficultyMenu()
QWidget* MainWindow::createDifficultyMenu()
{
    QWidget *page = new QWidget;
    page->setStyleSheet("background-color: #1a1a2e;");

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(40, 20, 40, 40);

    // === 顶部导航 ===
    QHBoxLayout *topBar = new QHBoxLayout;

    QPushButton *backBtn = new QPushButton("← 返回");
    backBtn->setFixedSize(100, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background: transparent; color: #8888AA;"
        "  font-size: 16px; border: 1px solid #444466; border-radius: 6px; }"
        "QPushButton:hover { background: #2a2a4e; }"
    );
    QObject::connect(backBtn, &QPushButton::clicked, [this]() {
        m_stack->setCurrentIndex(0);
    });

    QLabel *title = new QLabel("选择难度");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 28px; color: white; font-weight: bold;");

    topBar->addWidget(backBtn);
    topBar->addStretch(1);
    topBar->addWidget(title);
    topBar->addStretch(2);  // 让标题视觉居中（因为左边有返回按钮）
    layout->addLayout(topBar);

    layout->addSpacing(40);

    // === 三个难度卡片 ===
    struct DiffInfo {
        QString name;       // 显示名称
        QString desc;       // 描述文字
        QString stars;      // 星标
        QString color;      // 主题色
        QString dataFile;   // 对应的 JSON 数据文件
    };

    QVector<DiffInfo> difficulties = {
        {"简单", "节奏稀疏，适合熟悉操作", "★☆☆", "#00B4D8", "easy.json"},
        {"普通", "节奏适中，标准游戏体验", "★★☆", "#FFD166", "normal.json"},
        {"困难", "节奏密集，挑战你的极限", "★★★", "#FF6B35", "hard.json"},
    };

    QVBoxLayout *cardsLayout = new QVBoxLayout;
    cardsLayout->setSpacing(16);

    for (const auto &diff : difficulties) {
        // 每张卡片是一个 QPushButton（整个卡片都可以点击）
        QPushButton *card = new QPushButton;
        card->setFixedHeight(90);
        card->setCursor(Qt::PointingHandCursor);
        card->setStyleSheet(QString(
            "QPushButton {"
            "  background: #222244;"
            "  border: 2px solid #333355;"
            "  border-radius: 12px;"
            "  text-align: left;"
            "  padding: 16px 24px;"
            "}"
            "QPushButton:hover {"
            "  background: #2a2a55;"
            "  border-color: %1;"
            "}"
        ).arg(diff.color));

        // 卡片内部的文字布局
        QHBoxLayout *cardLayout = new QHBoxLayout(card);
        cardLayout->setContentsMargins(20, 10, 20, 10);

        // 左侧：星标 + 难度名
        QVBoxLayout *leftSide = new QVBoxLayout;
        QLabel *starsLabel = new QLabel(diff.stars);
        starsLabel->setStyleSheet(QString("font-size: 18px; color: %1;").arg(diff.color));
        QLabel *nameLabel = new QLabel(diff.name);
        nameLabel->setStyleSheet("font-size: 22px; color: white; font-weight: bold;");
        leftSide->addWidget(starsLabel);
        leftSide->addWidget(nameLabel);

        // 右侧：描述
        QLabel *descLabel = new QLabel(diff.desc);
        descLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        descLabel->setStyleSheet("font-size: 14px; color: #666699;");

        cardLayout->addLayout(leftSide);
        cardLayout->addStretch(1);
        cardLayout->addWidget(descLabel);

        // 点击卡片 → 设置难度 → 进入游戏
        QObject::connect(card, &QPushButton::clicked, [this, diff]() {
            // TODO: 把 diff.dataFile 传给 GameScene
            // m_scene->loadDifficulty(diff.dataFile);
            m_stack->setCurrentIndex(2);  // 切到游戏页面
        });

        cardsLayout->addWidget(card);
    }

    layout->addLayout(cardsLayout);
    layout->addStretch(1);

    return page;
}
```

### 6.3 设计要点

**整张卡片都是按钮**：用 `QPushButton` 放一个大卡片比用"卡片 + 内部小按钮"更符合游戏的操作习惯。玩家不用精确点中一个小按钮，点卡片任意位置都行。

**hover 状态**：鼠标悬停时卡片边框变色，给玩家视觉反馈"这个可以点"。

**数据传递**：`diff.dataFile` 是难度对应的 JSON 文件名。点击时传给 GameScene，让它加载对应的关卡数据。数据传递的方式见第 10 节。

---

## 7. 暂停菜单（覆盖层）

游戏进行中按 Esc，弹出一个半透明的暂停面板浮在游戏画面上，而不是切走整个页面。

### 7.1 实现思路

暂停菜单是一个独立的 `QWidget`，平时隐藏，按 Esc 时显示在最上面：

```
┌────────── 游戏画面 ──────────┐
│                              │
│    ┌──────────────────┐      │
│    │                  │      │
│    │    游 戏 暂 停    │      │  ← 半透明黑色遮罩
│    │                  │      │
│    │   [继续游戏]      │      │
│    │   [返回菜单]      │      │
│    │                  │      │
│    └──────────────────┘      │
│                              │
└──────────────────────────────┘
```

### 7.2 PauseOverlay 类

> 📁 新建 `src/PauseOverlay.h`：

```cpp
#ifndef PAUSEOVERLAY_H
#define PAUSEOVERLAY_H

#include <QWidget>

class QPushButton;

class PauseOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit PauseOverlay(QWidget *parent = nullptr);

    void showOverlay();   // 显示暂停菜单
    void hideOverlay();   // 隐藏继续游戏

signals:
    void resumeClicked();   // "继续游戏"被点击
    void quitClicked();     // "返回菜单"被点击

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    QPushButton *m_resumeBtn;
    QPushButton *m_quitBtn;
};

#endif
```

> 📁 新建 `src/PauseOverlay.cpp`：

```cpp
#include "PauseOverlay.h"
#include <QPushButton>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QLabel>

PauseOverlay::PauseOverlay(QWidget *parent)
    : QWidget(parent)
{
    // 初始隐藏
    hide();

    // 半透明黑色背景
    setStyleSheet("background-color: rgba(0, 0, 0, 180);");

    // === 居中布局 ===
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);

    // 标题
    QLabel *title = new QLabel("游戏暂停");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 36px; color: white; font-weight: bold;");
    layout->addWidget(title);

    layout->addSpacing(30);

    // 按钮样式
    QString btnStyle =
        "QPushButton {"
        "  background: #FF6B35; color: white; font-size: 20px;"
        "  padding: 12px 40px; border: none; border-radius: 8px;"
        "  min-width: 200px;"
        "}"
        "QPushButton:hover { background: #FF8C5A; }";

    // "继续游戏" 按钮
    m_resumeBtn = new QPushButton("继续游戏 (Esc)");
    m_resumeBtn->setStyleSheet(btnStyle);
    m_resumeBtn->setCursor(Qt::PointingHandCursor);
    QObject::connect(m_resumeBtn, &QPushButton::clicked,
                     this, &PauseOverlay::hideOverlay);
    layout->addWidget(m_resumeBtn, 0, Qt::AlignCenter);

    layout->addSpacing(12);

    // "返回菜单" 按钮
    m_quitBtn = new QPushButton("返回菜单");
    m_quitBtn->setStyleSheet(btnStyle);
    m_quitBtn->setCursor(Qt::PointingHandCursor);
    QObject::connect(m_quitBtn, &QPushButton::clicked,
                     this, &PauseOverlay::quitClicked);
    layout->addWidget(m_quitBtn, 0, Qt::AlignCenter);
}

void PauseOverlay::showOverlay()
{
    // 撑满整个父窗口
    if (parentWidget())
        setGeometry(parentWidget()->rect());
    show();
    raise();  // 提到最上面
    setFocus();
}

void PauseOverlay::hideOverlay()
{
    hide();
    emit resumeClicked();
}

void PauseOverlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        hideOverlay();  // 再按一次 Esc 继续游戏
    }
    QWidget::keyPressEvent(event);
}
```

> ⚠️ **别忘了！** 新建了 `src/PauseOverlay.h` 和 `src/PauseOverlay.cpp`，必须加到 `CMakeLists.txt` 的 `add_executable` 列表里，否则编译报 `undefined reference`。

### 7.3 在 MainWindow 中集成暂停

> 📁 `MainWindow.h` — 在 `private` 区域新增成员：
> 
> ```cpp
> PauseOverlay *m_pauseOverlay;
> ```
> 
> 📁 `MainWindow.cpp` — `setupUI()` 中**创建完 m_stack 之后**加入：

```cpp
// 创建暂停覆盖层（注意 parent 必须是 this，不是 m_stack 里的某一页）
m_pauseOverlay = new PauseOverlay(this);
m_pauseOverlay->hide();

connect(m_pauseOverlay, &PauseOverlay::resumeClicked, [this]() {
    m_scene->startGame();           // 恢复游戏计时器
});
connect(m_pauseOverlay, &PauseOverlay::quitClicked, [this]() {
    m_pauseOverlay->hide();
    m_scene->endGame();             // 停止游戏循环
    m_audio->stop();                // 停止音乐
    m_stack->setCurrentIndex(0);    // 回到主菜单
});
```

> 📁 `MainWindow.cpp` — 修改 `keyPressEvent()`，在函数开头加入 Esc 处理：

```cpp
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Esc → 暂停/继续
    if (event->key() == Qt::Key_Escape) {
        if (m_stack->currentIndex() == 2) {     // 只在游戏页面响应 Esc
            if (m_pauseOverlay->isVisible()) {
                m_pauseOverlay->hideOverlay();  // 已暂停 → 继续
            } else {
                m_scene->endGame();             // 暂停游戏
                m_pauseOverlay->showOverlay();  // 显示暂停菜单
            }
        }
        return;
    }

    // ... 原有的上下键逻辑（保持不变）
}
```

---

## 8. 样式表进阶

### 8.1 Qt Style Sheet 语法

Qt 的样式表和 CSS 几乎一模一样：

```cpp
button->setStyleSheet(
    "QPushButton {"                    // 选择器：应用到哪个类
    "  background-color: #FF6B35;"     // 属性：值
    "  color: white;"
    "  font-size: 22px;"
    "  border: 2px solid #FF8C5A;"
    "  border-radius: 10px;"
    "  padding: 12px 30px;"
    "}"
    "QPushButton:hover {"              // 伪状态：鼠标悬停时
    "  background-color: #FF8C5A;"
    "}"
    "QPushButton:pressed {"            // 伪状态：按下时
    "  background-color: #CC5522;"
    "}"
);
```

### 8.2 常用伪状态

| 伪状态         | 触发条件                      |
| ----------- | ------------------------- |
| `:hover`    | 鼠标悬停                      |
| `:pressed`  | 鼠标按下                      |
| `:checked`  | 被选中（勾选框、单选按钮）             |
| `:disabled` | 被禁用 (`setEnabled(false)`) |
| `:focus`    | 获得键盘焦点                    |

### 8.3 常用属性速查

| 属性                          | 作用      | 示例                            |
| --------------------------- | ------- | ----------------------------- |
| `background-color`          | 背景色     | `#FF6B35` 或 `rgb(255,107,53)` |
| `color`                     | 文字颜色    | `white` 或 `#FFFFFF`           |
| `font-size`                 | 字号      | `22px`                        |
| `font-weight`               | 加粗      | `bold`                        |
| `border`                    | 边框      | `2px solid #333`              |
| `border-radius`             | 圆角      | `10px`                        |
| `padding`                   | 内边距     | `12px 30px`（上下 左右）            |
| `margin`                    | 外边距     | `10px`                        |
| `min-width` / `max-width`   | 最小/最大宽度 | `200px`                       |
| `min-height` / `max-height` | 最小/最大高度 | `50px`                        |

### 8.4 全局样式——一次设置，全部生效

> 📁 `src/main.cpp` — 在 `app.exec()` 之前设置：

```cpp
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 全局样式：应用到所有控件
    app.setStyleSheet(
        "QPushButton {"
        "  font-family: 'Microsoft YaHei';"  // 中文字体
        "}"
        "QWidget {"
        "  font-family: 'Microsoft YaHei';"
        "}"
    );

    MainWindow window;
    window.show();
    return app.exec();
}
```

也可以把整个样式表写在一个 `.qss` 文件里，用文件加载：

> 📁 `src/main.cpp` — 替代上面直接写样式字符串的方式：

```cpp
QFile styleFile("assets/style.qss");
styleFile.open(QFile::ReadOnly);
QString style = QString::fromUtf8(styleFile.readAll());
app.setStyleSheet(style);
```

这样做的好处：修改样式不用重新编译，改 `.qss` 文件后重跑程序即可。

---

## 9. 页面切换动画

### 9.1 淡入淡出

`QStackedWidget` 本身没有动画。我们给页面切换加一个简单的透明度过渡：

> 📁 `MainWindow.h` — 在 `private` 区域声明：
> 
> ```cpp
> void switchPage(int targetIndex);
> ```
> 
> 顶部新增 include：
> 
> ```cpp
> #include <QPropertyAnimation>
> #include <QGraphicsOpacityEffect>
> ```
> 
> 📁 `MainWindow.cpp` — 实现：

```cpp
void MainWindow::switchPage(int targetIndex)
{
    QWidget *currentPage = m_stack->currentWidget();
    QWidget *targetPage  = m_stack->widget(targetIndex);

    if (!currentPage) {
        m_stack->setCurrentIndex(targetIndex);
        return;
    }

    // 1. 给当前页加透明度特效
    QGraphicsOpacityEffect *fadeOut = new QGraphicsOpacityEffect(currentPage);
    currentPage->setGraphicsEffect(fadeOut);
    QPropertyAnimation *animOut = new QPropertyAnimation(fadeOut, "opacity");
    animOut->setDuration(300);  // 300 毫秒
    animOut->setStartValue(1.0);
    animOut->setEndValue(0.0);

    QObject::connect(animOut, &QPropertyAnimation::finished, [=]() {
        currentPage->setGraphicsEffect(nullptr);  // 清除特效

        // 2. 切换页面
        m_stack->setCurrentIndex(targetIndex);

        // 3. 新页面淡入
        QGraphicsOpacityEffect *fadeIn = new QGraphicsOpacityEffect(targetPage);
        targetPage->setGraphicsEffect(fadeIn);
        QPropertyAnimation *animIn = new QPropertyAnimation(fadeIn, "opacity");
        animIn->setDuration(300);
        animIn->setStartValue(0.0);
        animIn->setEndValue(1.0);

        QObject::connect(animIn, &QPropertyAnimation::finished, [=]() {
            targetPage->setGraphicsEffect(nullptr);
        });
        animIn->start(QAbstractAnimation::DeleteWhenStopped);
    });
    animOut->start(QAbstractAnimation::DeleteWhenStopped);
}
```

### 9.2 原理速解

```
切换过程（共 0.6 秒）：

旧页面：[████████] → [████░░░░] → [░░░░░░░░]  (0→0.3s 淡出)
                                        ↓ 瞬间切换（通过 setCurrentIndex）
新页面：[░░░░░░░░] → [░░░░████] → [████████]  (0.3→0.6s 淡入)
```

`QGraphicsOpacityEffect` 给 widget 加了一个"透明度滤镜"。`QPropertyAnimation` 驱动 `opacity` 属性从 1.0 渐变到 0.0（300ms），再反过来从 0.0 到 1.0。

`DeleteWhenStopped` 表示动画播完后自动删除自己，不用手动 `delete`。

---

## 10. 与游戏场景的集成

### 10.1 整体架构

```
MainWindow
├── QStackedWidget (m_stack)
│   ├── [0] 主菜单页面 (QWidget)
│   │       └── 三个按钮 → setCurrentIndex()
│   ├── [1] 难度选择页面 (QWidget)
│   │       └── 三张难度卡片 → 设置难度 + setCurrentIndex(2)
│   └── [2] 游戏页面 (QWidget)
│           ├── QGraphicsView
│           │   └── GameScene (已经写好的)
│           └── PauseOverlay (浮动在最上面)
```

### 10.2 数据传递：选了什么难度

```cpp
// 在难度选择页中：
QObject::connect(card, &QPushButton::clicked, [this, diff]() {
    m_scene->loadLevel(diff.dataFile);  // 告诉 GameScene 加载哪个 JSON
    m_stack->setCurrentIndex(2);        // 切到游戏页
    m_scene->startGame();               // 开始游戏
});
```

`GameScene` 增加一个加载函数：

> 📁 `src/GameScene.h` — 在 `public` 区域新增声明：
> 
> ```cpp
> void loadLevel(const QString &jsonPath);
> ```
> 
> 📁 `src/GameScene.cpp` — 新增实现：

```cpp
void GameScene::loadLevel(const QString &jsonPath)
{
    // 读取 JSON，填充 m_spawnQueue
    // 具体解析逻辑见 data-contract
}
```

### 10.3 回到主菜单

> 📁 `MainWindow.h` — `private` 区域声明：
> 
> ```cpp
> void returnToMenu();
> ```
> 
> 📁 `MainWindow.cpp` — 实现：

```cpp
void MainWindow::returnToMenu()
{
    m_scene->endGame();             // 停止计时器
    m_audio->stop();                // 停止音乐
    m_stack->setCurrentIndex(0);    // 切回主菜单
}
```

---

## 11. 完整代码汇总

### 11.1 MainWindow.h

> 📁 完整文件：`src/MainWindow.h`

```cpp
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QKeyEvent>

class QStackedWidget;
class GameScene;
class AudioPlayer;
class PauseOverlay;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setupUI();
    void setupStackedWidget();

    QStackedWidget *m_stack;
    GameScene      *m_scene;
    AudioPlayer    *m_audio;
    PauseOverlay   *m_pauseOverlay;
};

#endif
```

### 11.2 MainWindow.cpp

> 📁 完整文件：`src/MainWindow.cpp`

```cpp
#include "MainWindow.h"
#include "GameScene.h"
#include "AudioPlayer.h"
#include "PauseOverlay.h"

#include <QStackedWidget>
#include <QGraphicsView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    setWindowTitle("RhythmDash");
    resize(960, 540);

    // 先创建 GameScene 和 AudioPlayer（按钮点击时需要引用它们）
    m_scene = new GameScene(this);
    m_audio = new AudioPlayer(this);

    // 暂停覆盖层
    m_pauseOverlay = new PauseOverlay(this);
    m_pauseOverlay->hide();
    connect(m_pauseOverlay, &PauseOverlay::resumeClicked, [this]() {
        m_scene->startGame();
    });
    connect(m_pauseOverlay, &PauseOverlay::quitClicked, [this]() {
        m_scene->endGame();
        m_audio->stop();
        m_stack->setCurrentIndex(0);
    });

    // 主布局
    m_stack = new QStackedWidget(this);
    m_stack->addWidget(createMainMenu());      // 0
    m_stack->addWidget(createDifficultyMenu()); // 1
    m_stack->addWidget(createGamePage());       // 2
    m_stack->setCurrentIndex(0);

    setCentralWidget(m_stack);
}

// === 页面 0：主菜单 ===
QWidget* MainWindow::createMainMenu()
{
    QWidget *page = new QWidget;
    page->setStyleSheet("background-color: #1a1a2e;");

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    QLabel *title = new QLabel("RhythmDash");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(
        "font-size: 64px; font-weight: bold; color: #FF6B35; padding-top: 80px;"
    );
    layout->addWidget(title);

    QLabel *subtitle = new QLabel("节奏跑酷");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("font-size: 24px; color: #8888AA;");
    layout->addWidget(subtitle);

    layout->addStretch(1);

    QVBoxLayout *btnLayout = new QVBoxLayout;
    btnLayout->setAlignment(Qt::AlignCenter);
    btnLayout->setSpacing(20);

    // 按钮创建函数
    auto makeBtn = [](const QString &text, const QString &color) {
        QPushButton *btn = new QPushButton(text);
        btn->setFixedSize(280, 60);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(QString(
            "QPushButton {"
            "  background-color: %1; color: white; font-size: 22px;"
            "  font-weight: bold; border: none; border-radius: 10px;"
            "}"
            "QPushButton:hover { background-color: %1; opacity: 0.8; }"
        ).arg(color));
        return btn;
    };

    QPushButton *startBtn = makeBtn("开始游戏", "#FF6B35");
    QPushButton *diffBtn  = makeBtn("难度选择", "#00B4D8");
    QPushButton *quitBtn  = makeBtn("退出游戏", "#444466");

    connect(startBtn, &QPushButton::clicked, [this]() {
        m_stack->setCurrentIndex(2);  // 直接开始
        m_scene->startGame();
    });
    connect(diffBtn, &QPushButton::clicked, [this]() {
        m_stack->setCurrentIndex(1);  // 先选难度
    });
    connect(quitBtn, &QPushButton::clicked, []() {
        QApplication::quit();
    });

    btnLayout->addWidget(startBtn, 0, Qt::AlignCenter);
    btnLayout->addWidget(diffBtn, 0, Qt::AlignCenter);
    btnLayout->addWidget(quitBtn, 0, Qt::AlignCenter);

    layout->addLayout(btnLayout);
    layout->addStretch(2);

    QLabel *version = new QLabel("v0.1.0");
    version->setAlignment(Qt::AlignCenter);
    version->setStyleSheet("color: #555577; font-size: 14px; padding-bottom: 20px;");
    layout->addWidget(version);

    return page;
}

// === 页面 1：难度选择 ===
QWidget* MainWindow::createDifficultyMenu()
{
    QWidget *page = new QWidget;
    page->setStyleSheet("background-color: #1a1a2e;");

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(40, 20, 40, 40);

    // 顶部
    QHBoxLayout *topBar = new QHBoxLayout;
    QPushButton *backBtn = new QPushButton("← 返回");
    backBtn->setFixedSize(100, 36);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setStyleSheet(
        "QPushButton { background: transparent; color: #8888AA;"
        "  font-size: 16px; border: 1px solid #444466; border-radius: 6px; }"
        "QPushButton:hover { background: #2a2a4e; }"
    );
    connect(backBtn, &QPushButton::clicked, [this]() {
        m_stack->setCurrentIndex(0);
    });

    QLabel *title = new QLabel("选择难度");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 28px; color: white; font-weight: bold;");

    topBar->addWidget(backBtn);
    topBar->addStretch(1);
    topBar->addWidget(title);
    topBar->addStretch(2);
    layout->addLayout(topBar);
    layout->addSpacing(40);

    // 难度卡片
    struct { QString name, desc, stars, color, dataFile; }
    diffs[] = {
        {"简单", "节奏稀疏，适合熟悉操作", "★☆☆", "#00B4D8", "easy.json"},
        {"普通", "节奏适中，标准游戏体验", "★★☆", "#FFD166", "normal.json"},
        {"困难", "节奏密集，挑战你的极限", "★★★", "#FF6B35", "hard.json"},
    };

    for (const auto &diff : diffs) {
        QPushButton *card = new QPushButton;
        card->setFixedHeight(90);
        card->setCursor(Qt::PointingHandCursor);
        card->setStyleSheet(QString(
            "QPushButton { background: #222244; border: 2px solid #333355;"
            "  border-radius: 12px; text-align: left; padding: 16px 24px; }"
            "QPushButton:hover { background: #2a2a55; border-color: %1; }"
        ).arg(diff.color));

        QHBoxLayout *cardLayout = new QHBoxLayout(card);
        QVBoxLayout *leftSide = new QVBoxLayout;
        QLabel *starsLabel = new QLabel(diff.stars);
        starsLabel->setStyleSheet(QString("font-size: 18px; color: %1;").arg(diff.color));
        QLabel *nameLabel = new QLabel(diff.name);
        nameLabel->setStyleSheet("font-size: 22px; color: white; font-weight: bold;");
        leftSide->addWidget(starsLabel);
        leftSide->addWidget(nameLabel);

        QLabel *descLabel = new QLabel(diff.desc);
        descLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        descLabel->setStyleSheet("font-size: 14px; color: #666699;");

        cardLayout->addLayout(leftSide);
        cardLayout->addStretch(1);
        cardLayout->addWidget(descLabel);

        connect(card, &QPushButton::clicked, [this, diff]() {
            // m_scene->loadLevel(diff.dataFile);  // 等 loadLevel 实现后取消注释
            m_stack->setCurrentIndex(2);
            m_scene->startGame();
        });

        layout->addWidget(card);
        layout->addSpacing(12);
    }

    layout->addStretch(1);
    return page;
}

// === 页面 2：游戏画面 ===
QWidget* MainWindow::createGamePage()
{
    QWidget *page = new QWidget;

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    QGraphicsView *view = new QGraphicsView(m_scene);
    view->setRenderHint(QPainter::Antialiasing);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setFrameStyle(QFrame::NoFrame);
    view->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    layout->addWidget(view);
    return page;
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Esc 暂停
    if (event->key() == Qt::Key_Escape) {
        if (m_stack->currentIndex() == 2) {
            m_scene->endGame();
            m_pauseOverlay->raise();
            m_pauseOverlay->showOverlay();
        }
        return;
    }

    // 游戏内的上下移动
    if (m_stack->currentIndex() == 2) {
        switch (event->key()) {
        case Qt::Key_Up:   case Qt::Key_W:
            m_scene->player()->goUp(); break;
        case Qt::Key_Down: case Qt::Key_S:
            m_scene->player()->goDown(); break;
        default:
            QMainWindow::keyPressEvent(event);
        }
    } else {
        QMainWindow::keyPressEvent(event);
    }
}
```

---

## 12. 常见问题

### Q1: 切换到游戏页面后键盘没反应？

大概率是**焦点问题**。`QPushButton` 被点击后会抢走键盘焦点，而 `keyPressEvent` 需要在 `MainWindow` 上才能触发。

**解决**：在切到游戏页后手动把焦点设回来：

> 📁 `MainWindow.cpp` — 修改 `createMainMenu()` 中 startBtn 的 connect：

```cpp
connect(startBtn, &QPushButton::clicked, [this]() {
    m_stack->setCurrentIndex(2);
    m_scene->startGame();
    setFocus();  // ← 关键：把焦点从按钮拿回到 MainWindow
});
```

### Q2: QStackedWidget 切换后，之前的页面会销毁吗？

不会。所有页面一直存在于内存中，只是被遮住了。这有好有坏：

- **好**：切回去不需要重新创建，状态保留
- **坏**：所有页面同时占内存

对于 RhythmDash 这种规模的游戏（总共 3-4 个页面），这不是问题。

### Q3: 暂停菜单为什么不放在 QStackedWidget 里？

暂停菜单是**覆盖层（Overlay）**，它浮在游戏画面上，而不是替换游戏画面。用户按 Esc 时希望看到游戏画面还在下面，只是被半透明遮罩盖住了。

如果放进 QStackedWidget，它会把游戏页面完全替换掉，回来后游戏画面要重新渲染——可能造成闪烁或状态丢失。

### Q4: 布局里的按钮位置不对？

检查是否混用了 `setGeometry` 和 Layout。**布局会自动管理控件的位置和大小**，如果你手动 `setGeometry`，会被布局覆盖掉。

### Q5: 按钮点击后一瞬间变蓝（Windows 默认样式）？

Qt 会给按钮加一个默认的系统外观。在按钮的 `setStyleSheet()` 字符串中加上 `:pressed` 状态即可覆盖：

```cpp
"QPushButton:pressed {"
"  background-color: #CC5522;"  // 按下时的颜色（比正常深一点）
"}"
```

---

> 本教程配合 `tutorial-qt.md` 使用。完成主教程第 9 章（音频播放）后再回来看这篇菜单教程，按顺序把主菜单、难度选择、暂停菜单一个个接进去。
