# RhythmDash Qt 开发教程 —— 从零到第一个游戏窗口

本教程面向零项目经验的初学者。每一个概念都会解释，每一步都有代码可以跑。

---

## 目录

1. [Git 与 GitHub 基础](#1-git-与-github-基础)
2. [Qt 6 环境搭建](#2-qt-6-环境搭建)
3. [Qt 项目结构说明](#3-qt-项目结构说明)
4. [Qt 核心概念速览](#4-qt-核心概念速览)
5. [第一章：显示一个窗口](#5-第一章显示一个窗口)
6. [第二章：在窗口里画画](#6-第二章在窗口里画画)
7. [第三章：键盘控制——让玩家动起来](#7-第三章键盘控制让玩家动起来)
8. [第四章：游戏循环——让画面动起来](#8-第四章游戏循环让画面动起来)
9. [第五章：音频播放与同步](#9-第五章音频播放与同步)
10. [第六章：菜单系统](#10-第六章菜单系统)
11. [日常开发工作流](#11-日常开发工作流)
12. [附录：常见问题与排错](#12-附录常见问题与排错)

---

## 1. Git 与 GitHub 基础

### 1.1 为什么需要 Git？

想象你写了一份文档，改了 20 次之后发现最初的版本才是对的——但你已经覆盖保存了。Git 就是解决这个问题的：它记录每次改动的快照，让你随时回到任何历史版本。

**三个核心概念：**

```
你的电脑                           GitHub 服务器
┌──────────┐                     ┌──────────┐
│ 工作目录  │  ← 你正在编辑的文件    │          │
├──────────┤                     │          │
│ 暂存区   │  ← 准备记录的文件      │  远程仓库 │
├──────────┤                     │          │
│ 本地仓库  │  ← 已记录的历史      │          │
└──────────┘                     └──────────┘
     ↑                                ↑
   git add  →  git commit  →  git push
```

- **工作目录**：就是你看到的文件夹，你在这里改代码
- **暂存区**：你挑出"这次要保存哪些改动"，放进去
- **本地仓库**：正式记录，每个版本都有编号
- **远程仓库（GitHub）**：备份在云端，也能和别人协作

### 1.2 日常操作流程

每次写完一段代码后，做这三步：

```bash
# 第一步：把改过的文件加入暂存区
git add <文件名>

# 第二步：正式记录，写一行备注说明改了什么
git commit -m "添加了菜单界面"

# 第三步：推送到 GitHub（备份到云端）
git push origin master
```

**实际例子：**

```bash
# 假设你修改了 main.cpp，新增了 MenuWidget.h 和 MenuWidget.cpp

git status                    # 查看改了哪些文件
git add src/main.cpp src/MenuWidget.h src/MenuWidget.cpp
git commit -m "新增菜单界面雏形"
git push origin master
```

### 1.3 常用 Git 命令速查

| 命令                        | 作用                  | 使用场景          |
| ------------------------- | ------------------- | ------------- |
| `git status`              | 查看哪些文件改了            | 开始工作前看一眼      |
| `git log --oneline`       | 查看提交历史              | 想看之前做了什么      |
| `git diff`                | 查看具体改了什么内容          | 提交前确认改动       |
| `git pull origin master`  | 拉取远程更新              | 协作时开始工作前先拉    |
| `git checkout -- <文件>`    | 撤销某个文件的改动           | 改错了想回到上次提交的状态 |
| `git reset --soft HEAD~1` | 撤销最近一次 commit（保留改动） | commit 写错了备注  |

### 1.4 .gitignore 是什么？

有些文件不应该上传到 GitHub——比如编译产物、缓存文件、机密配置。

项目根目录的 `.gitignore` 文件就是列出哪些东西 Git 要忽略：

```
# 编译产物
build/

# 生成的关卡数据（本地运行脚本就会产生）
assets/data/*.json

# Python 缓存
scripts/__pycache__/

# VS 配置
.vs/
```

一行一个规则。`*` 是通配符，`/` 结尾表示整个文件夹。

### 1.5 协作时的黄金规则

**开始工作前：**

```bash
git pull origin master    # 先拉最新代码
```

**结束时：**

```bash
git add <文件>
git commit -m "清楚描述改了什么"
git push origin master
```

---

## 2. Qt 6 环境搭建

### 2.1 Qt 是什么？

Qt 是一个 C++ 框架，提供了一套"搭积木"的工具——窗口、按钮、文本框、绘图画布，全部现成可用。很多知名软件都用 Qt 写的（VirtualBox、WPS、Telegram Desktop）。

RhythmDash 用 Qt 的原因：

- 跨平台：Windows / Mac / Linux 都能跑
- 内置绘图系统：不需要学 OpenGL 就能做 2D 游戏
- 内置音频播放：不需要额外库
- 文档好：每个类都有清晰的官方文档

### 2.2 安装步骤

**第一步：下载安装器**

访问 https://www.qt.io/download-qt-installer

选择 "Download for Windows"，下载 `qt-online-installer-windows-x64-*.exe`（约 50MB）。

**第二步：注册 Qt 账号**

运行安装器，登录界面点 "Sign up" 注册。用邮箱即可，免费。

**第三步：选择组件（最重要）**

安装器会列出很多版本。按以下勾选：

```
展开 Qt → 选一个 Qt 6.x 版本（6.7 或 6.8）→ 勾选：
  ☑ MSVC 2022 64-bit

展开 Qt → Developer and Designer Tools：
  ☑ CMake
  ☑ Ninja（可选，加速编译）
```

**第四步：安装路径**

默认 `C:\Qt\`，保持即可。下载约 2-3 GB。

### 2.3 验证安装

安装完成后，打开 Visual Studio → 创建新项目 → 搜索 "Qt"。
如果看到 "Qt Widgets Application" 模板，说明安装成功。

如果看不到：VS → 扩展 → 管理扩展 → 搜索 "Qt Visual Studio Tools" → 安装。

---

## 3. Qt 项目结构说明

一个典型的 Qt 项目长这样：

```
src/
├── CMakeLists.txt          ← 项目配置（告诉编译器：需要哪些文件、哪些库）
├── main.cpp                ← 程序入口
├── MainWindow.h            ← 主窗口声明
├── MainWindow.cpp          ← 主窗口实现
├── Player.h                ← 玩家声明
├── Player.cpp              ← 玩家实现
└── ...
```

### 3.1 头文件（.h）和源文件（.cpp）的区别

C++ 里每个类分两个文件写：

**.h 头文件 = "目录"**
声明这个类有什么、能做什么，但不写具体怎么实现。

```cpp
// Player.h
class Player {
public:
    void goUp();       // 声明：玩家可以向上移动
    void goDown();     // 声明：玩家可以向下移动
private:
    int m_direction;   // 声明：记录当前方向
};
```

**.cpp 源文件 = "正文"**
具体实现。

```cpp
// Player.cpp
#include "Player.h"

void Player::goUp() {
    m_direction = -1;      // 具体实现：把方向改成向上
}
void Player::goDown() {
    m_direction = 1;       // 具体实现：把方向改成向下
}
```

### 3.2 CMakeLists.txt 的作用

CMake 是一份"盖楼说明书"——告诉编译器：这个项目需要哪些文件，依赖哪些库。

```cmake
cmake_minimum_required(VERSION 3.16)
project(RhythmDash VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)                         # Qt 特有：自动处理信号/槽

find_package(Qt6 REQUIRED COMPONENTS
    Widgets          # 窗口和按钮等基础控件
    Multimedia       # 音频播放（后面会用到）
)

add_executable(RhythmDash
    main.cpp
    MainWindow.h    MainWindow.cpp
    Player.h        Player.cpp
    ScrollingBackground.h   ScrollingBackground.cpp
    GameEntity.h    GameEntity.cpp
    GameScene.h     GameScene.cpp
    # 每新增一个 .h/.cpp 文件，在这里加一行
)

target_link_libraries(RhythmDash PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
)
```

**日常维护：** 每次你新建一个 `.h` 或 `.cpp` 文件，就把它加进 `add_executable` 的列表里，否则编译会报 "undefined reference"。

---

## 4. Qt 核心概念速览

### 4.1 信号与槽（Signal & Slot）

这是 Qt 最重要的机制。想象一个按钮被按下，需要通知另一个地方做出反应。

```
按钮按下  →  【信号 signal】 →  【槽 slot】→  执行响应函数
(事件发生)                                  (处理事件)
```

**例子：**

```cpp
QPushButton *btn = new QPushButton("退出");
connect(btn, &QPushButton::clicked,     // 信号：按钮被点击
        this, &QWidget::close);          // 槽：窗口关闭
```

读作："把 btn 的 clicked 信号连接到 this 的 close 槽。clicked 发出时自动调用 close。"

**类比：** 信号是门铃按钮，槽是门铃。按按钮（信号）→ 门铃响（槽）。`connect` 就是布线的过程。

### 4.2 QWidget、QGraphicsView 和 QGraphicsScene

Qt 的图形界面像一层层叠起来的画布：

```
QMainWindow（主窗口）
    ├── 菜单栏
    ├── 工具栏
    └── 中央区域
         └── QGraphicsView（取景器：决定窗口里显示哪一块）
              └── QGraphicsScene（场景：所有游戏对象所在的虚拟空间）
                   ├── QGraphicsPixmapItem（玩家——现在是方块，以后可换图片）
                   ├── QGraphicsPixmapItem（障碍物——同款可替换）
                   ├── QGraphicsPixmapItem ×2（背景图块，循环滚动）
                   └── QGraphicsTextItem（文字）
```

- **QGraphicsScene** = 舞台。你往上面放演员（方块、圆圈、文字）。
- **QGraphicsView** = 观众席的窗口。观众通过这个窗口看舞台。
- **QGraphicsItem** = 演员。所有你能看到的东西都是 Item。

### 4.3 QTimer —— 游戏的心脏

游戏不是渲染一次就结束了，而是每秒刷新几十次，每次画面推进一帧。

```cpp
QTimer *timer = new QTimer(this);
connect(timer, &QTimer::timeout, this, &GameScene::tick);
timer->start(16);  // 每 16 毫秒触发一次（≈ 60 FPS）
```

- `16` 毫秒 ≈ 每秒 60 次 = 60 FPS
- `tick()` 里做的事：移动实体、检测碰撞、更新画面
- 这叫**游戏循环（Game Loop）**

---

## 5. 第一章：显示一个窗口

### 目标

写一个最小程序——弹出一个深色背景的空白窗口。

### 5.1 main.cpp —— 所有程序的入口

```cpp
#include <QApplication>
#include <QMainWindow>

int main(int argc, char *argv[])
{
    // 1. 创建 QApplication（每个 Qt 程序必须有的启动器）
    QApplication app(argc, argv);

    // 2. 创建主窗口
    QMainWindow window;
    window.setWindowTitle("RhythmDash");
    window.resize(960, 540);
    window.setStyleSheet("background-color: #1a1a2e;");

    // 3. 显示窗口
    window.show();

    // 4. 进入事件循环（程序开始等待用户操作）
    return app.exec();
}
```

### 5.2 编译运行

VS 中按 `Ctrl+F5`（直接运行）。应该看到一个深色空白窗口。

### 5.3 逐行解释

| 代码                             | 做什么       | 为什么需要            |
| ------------------------------ | --------- | ---------------- |
| `QApplication app(argc, argv)` | 初始化 Qt 框架 | 每个 Qt 程序第一行必须写   |
| `QMainWindow window`           | 创建一个窗口对象  | 带标题栏的标准窗口        |
| `setWindowTitle(...)`          | 设置标题栏文字   | 不然标题栏是空的         |
| `resize(960, 540)`             | 设置窗口像素大小  | 16:9 比例          |
| `setStyleSheet(...)`           | 设置 CSS 样式 | Qt 支持类似网页的 CSS   |
| `window.show()`                | 让窗口显示出来   | 默认不可见，必须调 show() |
| `app.exec()`                   | 启动事件循环    | 程序开始"等"用户操作      |

### 5.4 自查清单

- [ ] 窗口弹出来了
- [ ] 标题栏显示 "RhythmDash"
- [ ] 窗口背景是深色的
- [ ] 可以拖动、最小化、关闭

---

## 6. 第二章：在窗口里画画

### 目标

在窗口中央放一个 QGraphicsView，里面放一个 QGraphicsScene，画几个彩色方块。

### 6.1 理解 QGraphicsView + QGraphicsScene

```
真实世界                              Qt 里的比喻
─────────────────────────────────────────────────────
一张巨大的画布                          QGraphicsScene
你拿手机对着画布拍照                     QGraphicsView
画布上的每一个图形                       QGraphicsItem
```

**关键：Scene 的坐标系独立于 View。** 把 Scene 设成 1920×1080 逻辑大小，无论窗口多大，View 都会自动缩放适配。

### 6.2 创建 MainWindow 类

不要把代码全堆在 main.cpp 里。用单独的 MainWindow 类。

**MainWindow.h**

```cpp
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QGraphicsView;
class QGraphicsScene;

class MainWindow : public QMainWindow
{
    Q_OBJECT  // Qt 必须的宏，开启信号/槽支持

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void setupUI();
    QGraphicsView  *m_view;
    QGraphicsScene *m_scene;
};

#endif
```

**MainWindow.cpp**

```cpp
#include "MainWindow.h"
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsRectItem>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    // 1. 创建场景（逻辑大小 1920×1080）
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, 1920, 1080);
    m_scene->setBackgroundBrush(QBrush(QColor("#1a1a2e")));

    // 2. 在场景里画几个彩色方块
    // addRect(x, y, 宽, 高, 画笔颜色, 填充颜色)
    m_scene->addRect(100, 400, 80, 80,
                     Qt::NoPen, QBrush(QColor("#FF6B35")));  // 橙红
    m_scene->addRect(400, 200, 80, 80,
                     Qt::NoPen, QBrush(QColor("#00B4D8")));  // 亮蓝
    m_scene->addRect(700, 600, 80, 80,
                     Qt::NoPen, QBrush(QColor("#FFD166")));  // 金黄

    // 3. 创建取景器
    m_view = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // 4. 取景器设为窗口中央
    setCentralWidget(m_view);
    setWindowTitle("RhythmDash");
    resize(960, 540);
}
```

**main.cpp**

```cpp
#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}
```

### 6.3 坐标系统说明

```
(0,0) ─────────────────────→ X 轴 (向右)
  │
  │    (100, 400)
  │     ┌─────┐                    ← 方块位置由其左上角决定
  │     │ 红  │                    x=100, y=400
  │     └─────┘                    宽=80, 高=80
  │
  ↓
Y 轴 (向下)
```

Qt 的坐标原点在**左上角**。Y 轴向下增长——这是计算机图形学的惯例。

### 6.4 自查清单

- [ ] 深色背景窗口弹出
- [ ] 看到三个不同颜色的方块
- [ ] 窗口缩放时方块跟着缩放

---

## 7. 第三章：键盘控制——让玩家动起来

### 目标

在场景里画一个白色方块代表玩家。**玩家的 X 坐标固定不动**（始终在画面左侧 200 像素处），按 ↑/W 向上移动，按 ↓/S 向下移动，不超出上下边界。画面通过**背景滚动**制造前进的视觉。

### 7.1 设计思路

```
                         ← 背景持续左移（制造前进感）
    ═══════════════════════════════════════
    [玩家]  ← 固定在 X=200，只上下移动
    ═══════════════════════════════════════
                         ← 障碍物也从右侧过来

Y 坐标
───── 200 ─── 上边界（玩家不能超过这里）
        │
        │  按 ↑/W：向上移动
    [玩家]  ← 固定在 X=200
        │  按 ↓/S：向下移动
        │
───── 600 ─── 下边界（玩家不能超过这里）
```

玩家的方块 X 坐标不动。背景和障碍物向左滚动，制造"向前跑"的视觉。玩家只响应上下键。

### 7.2 Player 类

**Player.h**

```cpp
#ifndef PLAYER_H
#define PLAYER_H

#include <QGraphicsPixmapItem>  // 改：用 PixmapItem，方便以后换图片

class Player : public QGraphicsPixmapItem  // 改：基类变了
{
public:
    explicit Player(QGraphicsItem *parent = nullptr);

    void goUp();      // 向上移动
    void goDown();    // 向下移动

    void advance(int phase) override;  // 每帧自动调用

private:
    int m_direction = 0;  // 0 = 不动，-1 = 向上，+1 = 向下

    // 删掉了 H_SPEED —— 玩家不再水平移动
    static constexpr int V_SPEED        = 8;   // 垂直速度（像素/帧）
    static constexpr int BOUND_TOP_Y    = 200; // 上边界
    static constexpr int BOUND_BOTTOM_Y = 600; // 下边界
    static constexpr int PLAYER_X       = 200; // 玩家固定 X（不再是初始位置，是锚点）
    static constexpr int PLAYER_SIZE    = 60;  // 方块大小
};

#endif // PLAYER_H
```

> **与之前的区别：** 基类从 `QGraphicsRectItem` 变成了 `QGraphicsPixmapItem`，删掉了 `H_SPEED`（水平速度），`PLAYER_X` 的语义从"初始位置"变成了"固定锚点"。`V_SPEED` 从 5 提高到 8，因为现在只有垂直方向有速度。

**Player.cpp**

```cpp
#include "Player.h"
#include <QPainter>
#include <algorithm>

Player::Player(QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)  // 改：基类构造函数
{
    // === 创建白色方块贴图 ===
    // 以后想换图片，只需要把下面这段改成：
    //   QPixmap pixmap("assets/player.png");
    //   setPixmap(pixmap.scaled(PLAYER_SIZE, PLAYER_SIZE));
    QPixmap pixmap(PLAYER_SIZE, PLAYER_SIZE);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setBrush(QBrush(QColor("#FFFFFF")));
    painter.setPen(Qt::NoPen);
    painter.drawRect(0, 0, PLAYER_SIZE, PLAYER_SIZE);
    painter.end();
    setPixmap(pixmap);

    // 初始位置：固定 X=200，Y 在上下边界的中间
    setPos(PLAYER_X, (BOUND_TOP_Y + BOUND_BOTTOM_Y) / 2);
}

void Player::goUp()
{
    m_direction = -1;  // 向上（Y 轴向下，-1 = 向上走）
}

void Player::goDown()
{
    m_direction = 1;   // 向下（Y 轴向下，+1 = 向下走）
}

void Player::advance(int phase)
{
    if (phase == 0) return;  // phase 0 是准备阶段，跳过

    // 只更新 Y 坐标，X 始终固定在 PLAYER_X
    qreal newY = pos().y() + m_direction * V_SPEED;

    // 不超出上下边界
    newY = std::clamp(newY, (qreal)BOUND_TOP_Y, (qreal)BOUND_BOTTOM_Y);

    setPos(PLAYER_X, newY);  // X 始终是 PLAYER_X，不再 += H_SPEED
}
```

> **与之前的区别：**
> 
> - 构造函数用 `QPainter` 在 `QPixmap` 上画了一个白色方块，而不是 `setRect()`+`setBrush()`。这样做的好处是：以后换图片素材时，只需把画方块的 5 行代码换成 `pixmap.load("player.png")` 即可，类的继承关系不用改。
> - `advance()` 中删掉了 `pos().x() + H_SPEED`，X 始终设为 `PLAYER_X`。玩家不再右移，只做上下运动。

### 7.3 处理键盘事件

在 MainWindow 中重写 `keyPressEvent()` 监听按键。

**MainWindow.h 中新增：**

```cpp
class Player;  // 前置声明，放在其他前置声明旁边

// 在 private 区域新增：
Player *m_player;

// 新增一个 protected 区域：
protected:
    void keyPressEvent(QKeyEvent *event) override;
```

**MainWindow.cpp 中 setupUI() 新增末尾：**

```cpp
// 5. 创建玩家
m_player = new Player();
m_scene->addItem(m_player);
```

**MainWindow.cpp 中新增 keyPressEvent：**

```cpp
#include <QKeyEvent>

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_W:
        m_player->goUp();
        break;
    case Qt::Key_Down:
    case Qt::Key_S:
        m_player->goDown();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}
```

### 7.4 让玩家动起来：加 QTimer

目前玩家还不会自己动——需要 QTimer 每帧调用场景的 `advance()`，Qt 会自动推动每一个 item 的 `advance()`。

**MainWindow.h 中新增：**

```cpp
#include <QTimer>

// 在 private 区域新增：
QTimer *m_timer;
```

**MainWindow.cpp 中 setupUI() 末尾新增：**

```cpp
// 6. 启动游戏循环
m_timer = new QTimer(this);
connect(m_timer, &QTimer::timeout, m_scene, [this]() {
    m_scene->advance();  // 每帧推进场景，Player::advance 会被自动调用
});
m_timer->start(16);  // 约 60fps
```

### 7.5 完整 MainWindow.h（修改后）

```cpp
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>

class QGraphicsView;
class QGraphicsScene;
class Player;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;  // 新增

private:
    void setupUI();

    QGraphicsView  *m_view;
    QGraphicsScene *m_scene;
    Player         *m_player;   // 新增
    QTimer         *m_timer;    // 新增
};

#endif
```

### 7.6 完整 MainWindow.cpp（修改后）

```cpp
#include "MainWindow.h"
#include "Player.h"
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QKeyEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    // 1. 场景
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, 1920, 1080);
    m_scene->setBackgroundBrush(QBrush(QColor("#1a1a2e")));

    // 2. 取景器
    m_view = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setCentralWidget(m_view);

    // 3. 玩家
    m_player = new Player();
    m_scene->addItem(m_player);

    // 4. 游戏循环
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, m_scene, [this]() {
        m_scene->advance();
    });
    m_timer->start(16);

    setWindowTitle("RhythmDash");
    resize(960, 540);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_W:
        m_player->goUp();
        break;
    case Qt::Key_Down:
    case Qt::Key_S:
        m_player->goDown();
        break;
    default:
        QMainWindow::keyPressEvent(event);
    }
}
```

### 7.7 行为说明

```
按 ↑ → 玩家向上移动
按 ↓ → 玩家向下移动
不按键 → 玩家停在当前 Y 位置
碰到上边界(200) → 停住，不会穿出去
碰到下边界(600) → 停住，不会穿出去
玩家 X 始终固定在 200，不左右移动
```

### 7.8 自查清单

- [ ] 窗口左侧（X=200）有一个白色方块
- [ ] 白色方块不会自动向右移动
- [ ] 按 ↑/W，方块向上移动
- [ ] 按 ↓/S，方块向下移动
- [ ] 不按键时方块停在原地
- [ ] 方块不会飞出上下边界

### 7.9 相比旧版的改动速查

如果你已经按旧版教程写完了代码，只需要改这些地方：

| 文件               | 行/位置      | 旧代码                                         | 新代码                                         |
| ---------------- | --------- | ------------------------------------------- | ------------------------------------------- |
| `Player.h`       | include   | `<QGraphicsRectItem>`                       | `<QGraphicsPixmapItem>`                     |
| `Player.h`       | 类声明       | `class Player : public QGraphicsRectItem`   | `class Player : public QGraphicsPixmapItem` |
| `Player.h`       | 成员变量      | `H_SPEED = 5`                               | 整行删掉                                        |
| `Player.h`       | 成员变量      | `V_SPEED = 5`                               | `V_SPEED = 8`                               |
| `Player.h`       | 成员变量      | `PLAYER_X = 300`                            | `PLAYER_X = 200`                            |
| `Player.cpp`     | include   | `<QBrush>`                                  | `<QPainter>`                                |
| `Player.cpp`     | 构造函数      | `QGraphicsRectItem(parent)`                 | `QGraphicsPixmapItem(parent)`               |
| `Player.cpp`     | 构造函数      | `setRect(...); setBrush(...); setPen(...);` | 用 QPainter 画方块（见上方代码）                       |
| `Player.cpp`     | advance() | `qreal newX = pos().x() + H_SPEED;`         | 整行删掉                                        |
| `Player.cpp`     | advance() | `setPos(newX, newY);`                       | `setPos(PLAYER_X, newY);`                   |
| `MainWindow.h`   | —         | **不需要改动**                                   | —                                           |
| `MainWindow.cpp` | —         | **不需要改动**                                   | —                                           |

改动量：Player.h 约 5 处，Player.cpp 约 10 行，MainWindow 零改动。

---

## 8. 第四章：游戏循环——让画面动起来

### 目标

三件事：

1. **背景循环滚动**——制造"向前跑"的视觉
2. **障碍物从右侧生成**，向左移动接近玩家
3. 用 GameScene 总管游戏逻辑，MainWindow 保持简洁

### 8.1 游戏循环的思想

```
帧 1 (0ms)：   [背景左移]  ·········  [玩家]←固定X=200
帧 2 (16ms)：  [背景左移]  ······   [■障碍]→
帧 3 (32ms)：  [背景左移]  ···  [■障碍]  ← 快碰到了！
```

每 16 毫秒：背景图块左移、障碍物左移。背景和障碍物同步滚动，玩家 X 坐标不动——视觉上就像玩家在向前跑。

### 8.2 移动速度怎么算？

场景宽 1920 像素。障碍物从 X=1920 出发，玩家固定在 X=200。

简化处理：障碍物提前 **2 秒** 生成在右侧。
速度 = (1920 - 200) / 2 ≈ 860 像素/秒 → 每帧约 14 像素。

背景的滚动速度应该**和障碍物一致**，否则会看起来像"在地上滑行"。

### 8.3 ScrollingBackground —— 循环滚动背景

两段相同的背景图块首尾相接，一起左移。当一块完全移出屏幕，就放到另一块右边，形成无限循环。

```
帧 N:   [图块A][图块B]          ← 两段拼接覆盖整个场景
帧 N+1:  [图块A][图块B]         ← 一起左移
...
当图块A移出左边界 → 放到图块B右边 → [图块B][图块A]
循环往复，永不断开
```

**ScrollingBackground.h**

```cpp
#ifndef SCROLLINGBACKGROUND_H
#define SCROLLINGBACKGROUND_H

#include <QObject>
#include <QGraphicsPixmapItem>

class QGraphicsScene;

// 管理两段循环左移的背景图块
class ScrollingBackground : public QObject
{
    Q_OBJECT
public:
    explicit ScrollingBackground(QGraphicsScene *scene,
        int sceneWidth, int sceneHeight,
        QObject *parent = nullptr);
    void advance();  // 每帧调用

private:
    QGraphicsPixmapItem *m_tileA;
    QGraphicsPixmapItem *m_tileB;
    int m_sceneWidth;
    qreal m_speed;  // 像素/秒
};
#endif
```

**ScrollingBackground.cpp**

```cpp
#include "ScrollingBackground.h"
#include <QGraphicsScene>
#include <QPainter>

static constexpr qreal SCREEN_WIDTH  = 1920.0;
static constexpr qreal ADVANCE_SEC   = 2.0;

ScrollingBackground::ScrollingBackground(QGraphicsScene *scene,
    int sceneWidth, int sceneHeight, QObject *parent)
    : QObject(parent), m_sceneWidth(sceneWidth)
{
    m_speed = SCREEN_WIDTH / ADVANCE_SEC;

    // === 生成一张背景图块 ===
    // 以后想换背景图，把下面这段改成：
    //   QPixmap tile("assets/background.png");
    //   tile = tile.scaled(sceneWidth, sceneHeight);
    QPixmap tile(sceneWidth, sceneHeight);
    tile.fill(QColor("#1a1a2e"));
    {
        QPainter p(&tile);
        // 微弱网格线，让滚动可见
        p.setPen(QPen(QColor(0x30, 0x30, 0x50), 1));
        for (int x = 0; x < sceneWidth; x += 80)
            p.drawLine(x, 0, x, sceneHeight);
        for (int y = 0; y < sceneHeight; y += 80)
            p.drawLine(0, y, sceneWidth, y);
        // 玩家活动区域的上下边界线
        p.setPen(QPen(QColor(0x50, 0x50, 0x70), 2));
        p.drawLine(0, 200, sceneWidth, 200);
        p.drawLine(0, 600, sceneWidth, 600);
        p.end();
    }

    // 两段图块首尾相接
    m_tileA = new QGraphicsPixmapItem();
    m_tileA->setPixmap(tile);
    m_tileA->setPos(0, 0);
    m_tileA->setZValue(-1);  // Z 值 -1 = 最底层，在玩家和障碍物后面
    scene->addItem(m_tileA);

    m_tileB = new QGraphicsPixmapItem();
    m_tileB->setPixmap(tile);
    m_tileB->setPos(sceneWidth, 0);
    m_tileB->setZValue(-1);
    scene->addItem(m_tileB);
}

void ScrollingBackground::advance()
{
    qreal step = m_speed / 60.0;  // 每帧位移（60fps）

    m_tileA->moveBy(-step, 0);
    m_tileB->moveBy(-step, 0);

    // 图块 A 完全移出左边界 → 放到 B 的右边
    if (m_tileA->pos().x() <= -m_sceneWidth) {
        m_tileA->setPos(m_tileB->pos().x() + m_sceneWidth, 0);
    }
    // 图块 B 完全移出左边界 → 放到 A 的右边
    if (m_tileB->pos().x() <= -m_sceneWidth) {
        m_tileB->setPos(m_tileA->pos().x() + m_sceneWidth, 0);
    }
}
```

> **关键解释：**
> 
> - `setZValue(-1)` 让背景图块始终渲染在最底层（Player 默认 Z=0，障碍物也是 0）
> - `m_speed / 60.0` 把"像素/秒"换算成"像素/帧"
> - 两个图块互相"追逐"：谁先出左边界，谁就跳到另一个后面继续跑
> - 现在画的是网格线背景，以后换成 `QPixmap("assets/background.png")` 就能用图片

### 8.4 GameEntity 类

**GameEntity.h**

```cpp
#ifndef GAMEENTITY_H
#define GAMEENTITY_H

#include <QGraphicsPixmapItem>

class GameEntity : public QGraphicsPixmapItem
{
public:
    // pixmap：外观贴图（现在画方块，以后换图）
    // y：生成位置的高度
    GameEntity(const QPixmap &pixmap, qreal y,
               QGraphicsItem *parent = nullptr);

    void advance(int phase) override;  // 每帧左移

private:
    qreal m_speed;  // 像素/秒
};

#endif
```

**GameEntity.cpp**

```cpp
#include "GameEntity.h"

static constexpr qreal SCREEN_WIDTH = 1920.0;
static constexpr qreal ADVANCE_SEC  = 2.0;  // 横穿屏幕需要的秒数

GameEntity::GameEntity(const QPixmap &pixmap, qreal y,
                       QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)
{
    m_speed = SCREEN_WIDTH / ADVANCE_SEC;
    setPixmap(pixmap);
    setPos(SCREEN_WIDTH, y);  // 从最右侧生成
}

void GameEntity::advance(int phase)
{
    if (phase == 0) return;
    setPos(pos().x() - m_speed / 60.0, pos().y());  // 左移
}
```

> **设计思路：** GameEntity 只关心"显示什么图、放在什么高度、向左移动"。至于是什么类型的音乐事件、用什么颜色——这些判断全部交给外面（GameScene 的 spawn 逻辑）决定。以后导入图片素材时，外面传 `QPixmap("assets/kick.png")` 进来就行，GameEntity 不用改一行代码。

### 8.5 GameScene 类——游戏总管

第三章我们把 QTimer 和 Player 都放在了 MainWindow 里。现在把游戏逻辑抽到一个单独的 GameScene 类中，让 MainWindow 保持简洁。

**GameScene.h**

```cpp
#ifndef GAMESCENE_H
#define GAMESCENE_H

#include <QGraphicsScene>
#include <QTimer>
#include <QVector>

class Player;
class GameEntity;
class ScrollingBackground;  // 新增

class GameScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit GameScene(QObject *parent = nullptr);

    void startGame();
    void stopGame();
    Player* player() const { return m_player; }

private slots:
    void tick();

private:
    QTimer *m_timer;
    Player *m_player;
    ScrollingBackground *m_background;  // 新增
    qint64  m_elapsedMs = 0;

    // 待生成的实体队列（后面从 JSON 填充）
    struct SpawnEntry {
        double  timeMs;
        QString type;
    };
    QVector<SpawnEntry> m_spawnQueue;
    int m_spawnIndex = 0;
};

#endif
```

**GameScene.cpp**

```cpp
#include "GameScene.h"
#include "Player.h"
#include "GameEntity.h"
#include "ScrollingBackground.h"

GameScene::GameScene(QObject *parent)
    : QGraphicsScene(parent)
{
    setSceneRect(0, 0, 1920, 1080);
    setBackgroundBrush(QBrush(QColor("#1a1a2e")));

    // 背景（必须在 Player 之前创建，Z 值保证它在最底层）
    m_background = new ScrollingBackground(this, 1920, 1080, this);

    m_player = new Player();
    addItem(m_player);

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &GameScene::tick);
}

void GameScene::startGame()
{
    m_elapsedMs = 0;
    m_spawnIndex = 0;
    m_timer->start(16);
}

void GameScene::stopGame()
{
    m_timer->stop();
}

void GameScene::tick()
{
    m_elapsedMs += 16;

    // 1. 更新背景滚动
    m_background->advance();

    // 2. 生成到时间的实体（提前 2 秒 = 2000ms）
    while (m_spawnIndex < m_spawnQueue.size()) {
        const SpawnEntry &entry = m_spawnQueue[m_spawnIndex];
        if (entry.timeMs - 2000 > m_elapsedMs) break;

        // 决定外观和高度（以后从配置或素材系统读取，现在先写简单的占位逻辑）
        QPixmap pixmap(60, 60);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setBrush(QBrush(QColor("#888888")));  // 统一灰色方块占位
        p.setPen(Qt::NoPen);
        p.drawRect(0, 0, 60, 60);
        p.end();

        qreal y = 400;  // 默认中间
        if (entry.type == "onset_kick" || entry.type == "hold_bass")       y = 600;
        if (entry.type == "onset_snare" || entry.type == "hold_melody")    y = 200;

        GameEntity *entity = new GameEntity(pixmap, y);
        addItem(entity);
        m_spawnIndex++;
    }

    // 3. 推进所有实体（包括玩家）
    advance();

    // 4. 清理飞出屏幕的实体
    QList<QGraphicsItem*> trash;
    for (QGraphicsItem *item : items()) {
        if (item->pos().x() < -100) {
            trash.append(item);
        }
    }
    for (QGraphicsItem *item : trash) {
        removeItem(item);
        delete item;
    }
}
```

### 8.6 更新 MainWindow

MainWindow 现在只需要创建 GameScene，不再直接管理 Player 和 QTimer。

**MainWindow.h 简化版：**

```cpp
// m_player 和 m_timer 删掉，换成：
class GameScene;
// ...
GameScene *m_scene;  // 类型从 QGraphicsScene* 改成 GameScene*
```

**MainWindow.cpp 的 setupUI()：**

```cpp
void MainWindow::setupUI()
{
    m_scene = new GameScene(this);       // 原来: new QGraphicsScene

    m_view = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setCentralWidget(m_view);

    setWindowTitle("RhythmDash");
    resize(960, 540);

    m_scene->startGame();  // 启动游戏循环
}
```

keyPressEvent 不变，仍然通过 `m_scene->player()->goUp()` 访问玩家。

> **MainWindow 的改动要点：**
> 
> - 原来 `QGraphicsScene` → 改为 `GameScene`（一个字母之差）
> - 原来手动 `m_player` / `m_timer` → 交给 GameScene 内部管理
> - `setupUI()` 末尾加一行 `m_scene->startGame()`

### 8.7 自查清单

- [ ] 背景网格持续左移，无缝循环
- [ ] 玩家白色方块固定在 X=200，不右移
- [ ] 按 ↑/↓ 可以控制玩家上下移动
- [ ] 实体从右侧生成，向左移动
- [ ] 不同实体有不同颜色
- [ ] 实体出屏后被自动清理

---

## 9. 第五章：音频播放与同步

### 目标

播放 MP3，游戏时间轴跟随音频进度。

### 9.1 Qt Multimedia

Qt 提供 `QMediaPlayer` 播放音频。需要在 CMakeLists.txt 中链接 `Qt6::Multimedia`（第三章的 CMakeLists.txt 已经写好了）。

### 9.2 AudioPlayer 类

**AudioPlayer.h**

```cpp
#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>

class AudioPlayer : public QObject
{
    Q_OBJECT

public:
    explicit AudioPlayer(QObject *parent = nullptr);

    void load(const QString &filePath);
    void play();
    void pause();
    void stop();
    qint64 positionMs() const;

signals:
    void positionChanged(qint64 ms);

private:
    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
};

#endif
```

**AudioPlayer.cpp**

```cpp
#include "AudioPlayer.h"

AudioPlayer::AudioPlayer(QObject *parent)
    : QObject(parent)
{
    m_player = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_player->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(1.0);

    connect(m_player, &QMediaPlayer::positionChanged,
            this,    &AudioPlayer::positionChanged);
}

void AudioPlayer::load(const QString &filePath)
{
    m_player->setSource(QUrl::fromLocalFile(filePath));
}

void AudioPlayer::play()  { m_player->play();  }
void AudioPlayer::pause() { m_player->pause(); }
void AudioPlayer::stop()  { m_player->stop();  }

qint64 AudioPlayer::positionMs() const
{
    return m_player->position();
}
```

### 9.3 接入游戏循环

在 GameScene（或 MainWindow）中：

```cpp
AudioPlayer *audio = new AudioPlayer(this);
audio->load("assets/audio/Aorist.mp3");

// 音频进度 → 驱动游戏时间
connect(audio, &AudioPlayer::positionChanged,
        this,  [this](qint64 ms) {
            m_elapsedMs = ms;
        });

audio->play();
```

这样游戏时间不再靠 `m_elapsedMs += 16` 累加，而是直接读取音频的精确位置，天然同步。

### 9.4 自查清单

- [ ] MP3 能正常播放
- [ ] 游戏时间内眼可见地与音乐对齐
- [ ] 暂停/停止功能正常

---

## 10. 第六章：菜单系统

### 目标

```
[主菜单] ──→ [难度选择] ──→ [游戏画面]
    ↑                          │
    └──────── 返回 ←───────────┘
```

### 10.1 推荐方案：QStackedWidget

想象一本翻页书，每一页是一个面板，一次只显示一页。

```cpp
QStackedWidget *stack = new QStackedWidget;

// 第 0 页：主菜单
QWidget *menuPage = createMainMenu(stack);
stack->addWidget(menuPage);

// 第 1 页：游戏画面
QGraphicsView *gameView = new QGraphicsView(m_scene);
stack->addWidget(gameView);

// 显示主菜单
stack->setCurrentIndex(0);
```

### 10.2 主菜单页面

```cpp
QWidget* createMainMenu(QStackedWidget *stack)
{
    QWidget *page = new QWidget;
    page->setStyleSheet("background-color: #1a1a2e;");

    // "开始游戏" 按钮
    QPushButton *startBtn = new QPushButton("开始游戏", page);
    startBtn->setStyleSheet(
        "QPushButton {"
        "  background: #FF6B35; color: white; font-size: 24px;"
        "  padding: 15px 40px; border: none; border-radius: 8px;"
        "}"
        "QPushButton:hover { background: #FF8C5A; }"
    );
    startBtn->setGeometry(360, 300, 240, 60);

    // "退出" 按钮
    QPushButton *quitBtn = new QPushButton("退出", page);
    quitBtn->setStyleSheet(startBtn->styleSheet());
    quitBtn->setGeometry(360, 400, 240, 60);

    QObject::connect(startBtn, &QPushButton::clicked, [stack]() {
        stack->setCurrentIndex(1);  // 切到难度选择页
    });
    QObject::connect(quitBtn, &QPushButton::clicked, []() {
        QApplication::quit();
    });

    return page;
}
```

### 10.3 页面流转结构

```cpp
// MainWindow 中
QStackedWidget *m_stack = new QStackedWidget;

m_stack->addWidget(createMainMenu(m_stack));       // index 0
m_stack->addWidget(createDifficultyMenu(m_stack));  // index 1
m_stack->addWidget(createGameView(m_stack));        // index 2

setCentralWidget(m_stack);
m_stack->setCurrentIndex(0);  // 初始显示主菜单
```

### 10.4 自查清单

- [ ] 启动先看到主菜单
- [ ] 点击"开始游戏"进入难度选择
- [ ] 选完难度进入游戏画面
- [ ] 游戏中有返回按钮
- [ ] 点击"退出"程序关闭

---

## 11. 日常开发工作流

### 11.1 每次写代码的标准流程

```
1. git pull origin master        ← 拉取最新代码
2. 写代码                         ← 改 .h / .cpp / CMakeLists.txt
3. 编译 (Ctrl+Shift+B)           ← 看有没有报错
4. 运行 (F5)                     ← 看效果
5. git status                    ← 看改了哪些文件
6. git add <文件>                ← 把改好的文件加入暂存
7. git commit -m "做了什么"       ← 保存一个版本
8. git push origin master        ← 推到 GitHub
```

### 11.2 编译报错怎么办？

| 错误类型                            | 常见原因                       | 解决办法                                          |
| ------------------------------- | -------------------------- | --------------------------------------------- |
| `undefined reference to`        | 忘了在 CMakeLists.txt 里加 .cpp | 把新文件加到 add_executable 里                       |
| `No such file or directory`     | include 路径写错了              | 检查 #include 里的路径                              |
| `'Q_OBJECT'` 相关错误               | .h 文件有 Q_OBJECT 但没被 moc 处理 | 确认有 `set(CMAKE_AUTOMOC ON)`                   |
| `cannot open file 'Qt6xxx.lib'` | Qt 模块没链接                   | 在 find_package 和 target_link_libraries 里加那个模块 |

### 11.3 有用的 VS 快捷键

| 快捷键              | 功能        |
| ---------------- | --------- |
| `Ctrl+Shift+B`   | 编译        |
| `F5`             | 调试运行      |
| `Ctrl+F5`        | 直接运行（不调试） |
| `F12`            | 跳转到定义     |
| `Ctrl+-`         | 跳回去       |
| `Ctrl+K, Ctrl+D` | 自动格式化代码   |

---

## 12. 附录：常见问题与排错

### Q1: VS 里搜不到 Qt 项目模板

**原因**：没装 "Qt Visual Studio Tools" 扩展。

**解决**：VS → 扩展 → 管理扩展 → 搜 "Qt Tools" → 安装。

### Q2: 运行时报错"找不到 Qt6xxx.dll"

**原因**：程序找不到 Qt 的 dll 文件。

**解决**：把 `C:\Qt\6.x\msvc2022_64\bin` 加到系统 PATH。或者 VS → 项目属性 → 调试 → 环境 → 添加 `PATH=C:\Qt\6.x\msvc2022_64\bin;%PATH%`。

### Q3: 窗口一闪就没了

**原因**：程序正常结束了，没有进入事件循环。

**解决**：确认 main.cpp 最后一行是 `return app.exec();`，不是 `return 0;`。

### Q4: 键盘按键没反应

**原因**：焦点不在正确的窗口上。

**解决**：在 MainWindow 构造函数中调用 `setFocus()`，或对 m_view 调用 `setFocusPolicy(Qt::StrongFocus)`。

### Q5: QGraphicsView 里图像变形

**原因**：View 的宽高比和 Scene 不一致。

**解决**：`m_view->fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);`

### Q6: push 失败"Connection refused"

**原因**：网络问题（GitHub 在国内可能间歇连不上）。

**解决**：

- 等几分钟再试
- 开 VPN/代理
- 在 VS Code / GitHub Desktop 里 push

### Q7: 实体从场景里消失了但没被删除（内存泄漏）

**原因**：忘了在 tick() 里 delete 飞出屏幕的 item。

**解决**：参考第四章 8.4 节 tick() 末尾的清理逻辑。

---

> 本文档会随着开发进展持续更新。遇到任何问题随时问我。
