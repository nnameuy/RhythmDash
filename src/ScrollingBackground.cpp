#include "ScrollingBackground.h"
#include "PixelArt.h"
#include <QPainter>
#include <QLinearGradient>
#include <QGraphicsScene>
#include <cstdlib>

ScrollingBackground::ScrollingBackground(QGraphicsScene* scene, int sceneWidth, int sceneHeight, QObject* parent)
	: QObject(parent), m_sceneWidth(sceneWidth), m_sceneHeight(sceneHeight)
{
	buildSkyLayer(scene, sceneWidth, sceneHeight);      // z=-5, 0.05x
	buildCloudLayer(scene, sceneWidth, sceneHeight);    // z=-4, 0.15x
	buildMountainLayer(scene, sceneWidth, sceneHeight); // z=-3, 0.30x
	buildHillLayer(scene, sceneWidth, sceneHeight);     // z=-2.5, 0.40x（新增丘陵过渡带）
	buildBuildingLayer(scene, sceneWidth, sceneHeight); // z=-2, 0.50x
	buildNearLayer(scene, sceneWidth, sceneHeight);     // z=-1, 1.00x

	// 静态月亮（在远山与丘陵之间）
	QPixmap moon = makePixelMoon(40, 2);
	m_moonItem = new QGraphicsPixmapItem(moon);
	m_moonItem->setPos(sceneWidth - 200, 20);
	m_moonItem->setZValue(-2.7);  // 远山(-3) < 月亮 < 丘陵(-2.5)
	scene->addItem(m_moonItem);

	/* #10 城市灯光闪烁定时器（每 2~3.5 秒更新） */
	m_cityLightsTimer = new QTimer(this);
	m_cityLightsTimer->setTimerType(Qt::PreciseTimer);
	connect(m_cityLightsTimer, &QTimer::timeout, this, &ScrollingBackground::rebuildBuildingTiles);
	m_cityLightsTimer->start(2200 + rand() % 1500);
}

/* ============================================================
 * 0 天空层：渐变深空 + 散布星星
 *   速度：基准 x 0.05（极慢，几乎静止）
 *   Z 值：-5
 * ============================================================ */
void ScrollingBackground::buildSkyLayer(QGraphicsScene* scene, int w, int h) {
	QPixmap tile(w, h);
	// 深空渐变色（顶深底浅）
	QLinearGradient grad(0, 0, 0, h);
	grad.setColorAt(0.0, QColor("#080820"));
	grad.setColorAt(0.6, QColor("#101035"));
	grad.setColorAt(1.0, QColor("#151540"));
	QPainter p(&tile);
	p.fillRect(0, 0, w, h, grad);

	// 散布像素星星（200颗，全屏分布，丰富多样）
	for (int i = 0; i < 200; i++) {
		int sx = rand() % w;
		int sy = rand() % h;  // 全屏分布
		int brightness = 100 + rand() % 156;  // 100~255
		int colorType = rand() % 4;
		QColor starColor;
		switch (colorType) {
			case 0: starColor = QColor(brightness, brightness, brightness + rand() % 30, brightness); break;      // 白
			case 1: starColor = QColor(brightness-30, brightness-20, brightness, brightness); break;               // 蓝白
			case 2: starColor = QColor(brightness, brightness, brightness-30, brightness); break;                  // 黄白
			case 3: starColor = QColor(brightness-30, brightness, brightness-10, brightness); break;               // 青白
		}
		int size = 1;
		if (rand() % 12 == 0) size = 2;   // 8% 亮星
		if (rand() % 40 == 0) size = 3;   // 2.5% 大星
		if (rand() % 100 == 0) size = 4;  // 1% 特大星
		p.fillRect(sx, sy, size, size, starColor);
	}

	// 添加十字形亮星（6颗）
	for (int i = 0; i < 6; i++) {
		int cx = rand() % w;
		int cy = rand() % (h * 3 / 4);
		QColor crossC(220, 230, 255, 200);
		p.fillRect(cx, cy - 1, 1, 3, crossC);  // 竖
		p.fillRect(cx - 1, cy, 3, 1, crossC);  // 横
	}

	p.end();

	BgLayer layer;
	layer.speedPxPerSec = BASE_SPEED * 0.05;
	layer.tileA = new QGraphicsPixmapItem(tile);
	layer.tileA->setPos(0, 0);
	layer.tileA->setZValue(-5);
	scene->addItem(layer.tileA);

	layer.tileB = new QGraphicsPixmapItem(tile);
	layer.tileB->setPos(w, 0);
	layer.tileB->setZValue(-5);
	scene->addItem(layer.tileB);

	m_layers.append(layer);
}

/* ============================================================
 * 1 云层：像素云朵
 *   速度：基准 x 0.15（缓慢漂移）
 *   Z 值：-4
 * ============================================================ */
void ScrollingBackground::buildCloudLayer(QGraphicsScene* scene, int w, int h) {
	QPixmap tile(w, h);
	tile.fill(Qt::transparent);

	QPainter p(&tile);
	// 3 朵积云，更小更自然，分散布局避免拥挤
	QPixmap cloud1 = makePixelCloud(32, 16, 4);  // 128x64 px（大云）
	QPixmap cloud2 = makePixelCloud(24, 12, 4);  //  96x48 px（中云）
	QPixmap cloud3 = makePixelCloud(20, 10, 4);  //  80x40 px（小云）

	p.drawPixmap(200, 30, cloud1);  // 128x64 px — 左侧大云
	p.drawPixmap(480, 50, cloud2);  //  96x48 px — 中间中云
	p.drawPixmap(740, 35, cloud3);  //  80x40 px — 右侧小云

	p.end();

	BgLayer layer;
	layer.speedPxPerSec = BASE_SPEED * 0.15;
	layer.tileA = new QGraphicsPixmapItem(tile);
	layer.tileA->setPos(0, 0);
	layer.tileA->setZValue(-4);
	scene->addItem(layer.tileA);

	layer.tileB = new QGraphicsPixmapItem(tile);
	layer.tileB->setPos(w, 0);
	layer.tileB->setZValue(-4);
	scene->addItem(layer.tileB);

	m_layers.append(layer);
}

/* ============================================================
 * 2 远山层：连绵山脉剪影 + 月亮
 *   速度：基准 x 0.3
 *   Z 值：-3
 * ============================================================ */
void ScrollingBackground::buildMountainLayer(QGraphicsScene* scene, int w, int h) {
	QPixmap tile(w, h);
	tile.fill(Qt::transparent);

	QPainter p(&tile);
	p.setPen(Qt::NoPen);

	// 三层圆润丘陵（半椭圆），远暗近亮，重叠形成连绵山脉
	// 使用弧形轮廓而非三角形，避免与游戏内三角障碍物美术冲突
	QColor farMnt("#101030");   // 远山：暗蓝黑
	QColor midMnt("#181840");   // 中山：深蓝紫
	QColor nearMnt("#202050");  // 近山：稍亮蓝紫

	// --- 最远层：低矮连绵丘陵 ---
	p.setBrush(farMnt);
	for (int x = -10; x < w + 30; ) {
		int hillW = 50 + rand() % 40;   // 椭圆宽度
		int hillH = 30 + rand() % 50;   // 椭圆高度（峰值）
		int cx = x + hillW / 2;
		p.drawEllipse(QPoint(cx, h), hillW / 2, hillH);  // 圆心在底部，只露上半
		x += hillW - 12;
	}

	// --- 中层：中等丘陵 ---
	p.setBrush(midMnt);
	for (int x = -5; x < w + 30; ) {
		int hillW = 60 + rand() % 50;
		int hillH = 55 + rand() % 80;
		int cx = x + hillW / 2;
		p.drawEllipse(QPoint(cx, h), hillW / 2, hillH);
		// 最高丘加雪冠
		if (hillH > 110) {
			int capW = 8 + rand() % 6;
			int capH = 3 + rand() % 3;
			p.fillRect(cx - capW/2, h - hillH, capW, capH, QColor("#E0E0F0"));
		}
		x += hillW - 14;
	}

	// --- 近层：较大丘陵 ---
	p.setBrush(nearMnt);
	for (int x = -5; x < w + 30; ) {
		int hillW = 70 + rand() % 45;
		int hillH = 45 + rand() % 60;
		int cx = x + hillW / 2;
		p.drawEllipse(QPoint(cx, h), hillW / 2, hillH);
		x += hillW - 16;
	}

	p.end();

	BgLayer layer;
	layer.speedPxPerSec = BASE_SPEED * 0.3;
	layer.tileA = new QGraphicsPixmapItem(tile);
	layer.tileA->setPos(0, 0);
	layer.tileA->setZValue(-3);
	scene->addItem(layer.tileA);

	layer.tileB = new QGraphicsPixmapItem(tile);
	layer.tileB->setPos(w, 0);
	layer.tileB->setZValue(-3);
	scene->addItem(layer.tileB);

	m_layers.append(layer);
}

/* ============================================================
 * 3 丘陵层：近山过渡带（介于远山和建筑之间）
 *   速度：基准 x 0.4
 *   Z 值：-2.5
 * ============================================================ */
void ScrollingBackground::buildHillLayer(QGraphicsScene* scene, int w, int h) {
	QPixmap tile(w, h);
	tile.fill(Qt::transparent);
	QPainter p(&tile);
	p.setPen(Qt::NoPen);

	QColor hillColor("#181838");  // 丘陵色：介于远山和建筑之间

	// 连绵起伏的圆润丘陵（半椭圆，避免三角与游戏障碍物冲突）
	p.setBrush(hillColor);
	for (int x = -10; x < w + 30; ) {
		int hillW = 60 + rand() % 50;
		int hillH = 25 + rand() % 35;
		int cx = x + hillW / 2;
		p.drawEllipse(QPoint(cx, h), hillW / 2, hillH);
		// 散布小树 / 灌木
		if (rand() % 3 == 0) {
			int tx = x + rand() % (hillW - 8);
			int th = 5 + rand() % 8;
			QColor treeC("#141430");
			p.fillRect(tx, h - hillH - th, 2, th, treeC);
			p.fillRect(tx - 2, h - hillH - 4, 6, 4, treeC);
		}
		x += hillW - 16;
	}

	p.end();

	BgLayer layer;
	layer.speedPxPerSec = BASE_SPEED * 0.4;
	layer.tileA = new QGraphicsPixmapItem(tile);
	layer.tileA->setPos(0, 0);
	layer.tileA->setZValue(-2.5);
	scene->addItem(layer.tileA);

	layer.tileB = new QGraphicsPixmapItem(tile);
	layer.tileB->setPos(w, 0);
	layer.tileB->setZValue(-2.5);
	scene->addItem(layer.tileB);

	m_layers.append(layer);
}

/* ============================================================
 * 4 建筑层：城市建筑剪影
 *   速度：基准 x 0.5
 *   Z 值：-2
 * ============================================================ */
void ScrollingBackground::buildBuildingLayer(QGraphicsScene* scene, int w, int h) {
	QPixmap tile(w, h);
	tile.fill(Qt::transparent);

	QPainter p(&tile);
	QColor buildingColor("#1a1a35");  // 建筑色（比之前稍亮）

	p.setPen(Qt::NoPen);
	p.setBrush(buildingColor);

	for (int x = -5; x < w + 10; ) {
		int bw, bh;

		// 多样化建筑高度：偶尔高楼，穿插矮楼
		int roll = rand() % 10;
		if (roll == 0) {
			bw = 18 + rand() % 10;
			bh = 100 + rand() % 80;  // 摩天楼 100~180
		} else if (roll < 3) {
			bw = 24 + rand() % 14;
			bh = 60 + rand() % 50;   // 中高楼 60~110
		} else if (roll < 6) {
			bw = 16 + rand() % 12;
			bh = 30 + rand() % 45;   // 普通楼 30~75
		} else {
			bw = 20 + rand() % 10;
			bh = 18 + rand() % 20;   // 矮楼 18~38
		}

		// 主体
		p.fillRect(x, h - bh, bw, bh, buildingColor);

		// 像素窗户（2×3 px 小格，比之前更细腻）
		QColor winOn("#303050");
		QColor winOff("#1d1d38");
		for (int wy = h - bh + 6; wy < h - 5; wy += 10) {
			for (int wx = x + 3; wx < x + bw - 3; wx += 7) {
				QColor wc = (rand() % 5 < 2) ? winOn : winOff;  // 40% 亮灯
				p.fillRect(wx, wy, 3, 4, wc);
			}
		}

		// 装饰：尖顶 / 天线 / 水塔
		if (bh > 80 && rand() % 3 == 0) {
			// 高楼天线
			int antH = 8 + rand() % 14;
			p.fillRect(x + bw/2 - 1, h - bh - antH, 2, antH, QColor("#1c1c38"));
			p.fillRect(x + bw/2 - 2, h - bh - antH + rand() % 4, 4, 2, QColor("#FF4444")); // 红灯
		} else if (bh > 40 && rand() % 4 == 0) {
			// 尖顶
			QPolygon roof;
			int apexH = 10 + rand() % 12;
			roof << QPoint(x + 2, h - bh) << QPoint(x + bw/2, h - bh - apexH) << QPoint(x + bw - 2, h - bh);
			p.drawPolygon(roof);
		}

		x += bw + 2;  // 建筑间距 2px
	}

	p.end();

	BgLayer layer;
	layer.speedPxPerSec = BASE_SPEED * 0.5;
	layer.tileA = new QGraphicsPixmapItem(tile);
	layer.tileA->setPos(0, 0);
	layer.tileA->setZValue(-2);
	scene->addItem(layer.tileA);

	layer.tileB = new QGraphicsPixmapItem(tile);
	layer.tileB->setPos(w, 0);
	layer.tileB->setZValue(-2);
	scene->addItem(layer.tileB);

	m_layers.append(layer);

	/* #10 保存建筑层 tile 引用，用于灯光闪烁 */
	m_buildingTileA = layer.tileA;
	m_buildingTileB = layer.tileB;
}

/* ============================================================
 * 5 近景层：网格线
 *   速度：基准 x 1.0（最快）
 *   Z 值：-1
 * ============================================================ */
void ScrollingBackground::buildNearLayer(QGraphicsScene* scene, int w, int h) {
	QPixmap tile(w, h);
	tile.fill(Qt::transparent);

	QPainter p(&tile);

	// 网格线
	p.setPen(QPen(QColor(0x30, 0x30, 0x50), 1));
	for (int x = 0; x < w; x += 80)
		p.drawLine(x, 0, x, h);
	for (int y = 0; y <= h; y += 90)
		p.drawLine(0, y, w, y);

	// 上下边界线
	p.setPen(QPen(QColor(0x50, 0x50, 0x70), 2));
	p.drawLine(0, 0, w, 0);
	p.drawLine(0, h, w, h);

	p.end();

	BgLayer layer;
	layer.speedPxPerSec = BASE_SPEED;
	layer.tileA = new QGraphicsPixmapItem(tile);
	layer.tileA->setPos(0, 0);
	layer.tileA->setZValue(-1);
	scene->addItem(layer.tileA);

	layer.tileB = new QGraphicsPixmapItem(tile);
	layer.tileB->setPos(w, 0);
	layer.tileB->setZValue(-1);
	scene->addItem(layer.tileB);

	m_layers.append(layer);
}

/* ============================================================
 * 每帧推进所有图层（视差滚动）
 * ============================================================ */
void ScrollingBackground::advance() {
	for (auto& layer : m_layers) {
		qreal step = layer.speedPxPerSec / 60.0;
		layer.tileA->moveBy(-step, 0);
		layer.tileB->moveBy(-step, 0);

		if (layer.tileA->x() <= -m_sceneWidth) {
			layer.tileA->setPos(layer.tileB->x() + m_sceneWidth, 0);
		}
		if (layer.tileB->x() <= -m_sceneWidth) {
			layer.tileB->setPos(layer.tileA->x() + m_sceneWidth, 0);
		}
	}
}

/* ============================================================
 * #10 重建建筑层 tile —— 随机切换窗口灯光
 * ============================================================ */
void ScrollingBackground::rebuildBuildingTiles() {
	int w = m_sceneWidth;
	int h = m_sceneHeight;

	// 重新生成建筑 tile（结构不变，窗口随机亮灭）
	auto makeTile = [&]() -> QPixmap {
		QPixmap tile(w, h);
		tile.fill(Qt::transparent);
		QPainter p(&tile);
		QColor buildingColor("#1a1a35");
		p.setPen(Qt::NoPen);
		p.setBrush(buildingColor);

		// 使用固定种子保证建筑结构不变
		int structSeed = 42;
		int winSeed = rand();  // 随机种子 → 窗口亮灭变化

		for (int x = -5; x < w + 10; ) {
			srand(structSeed + x);
			int bw, bh;
			int roll = rand() % 10;
			if (roll == 0)         { bw = 18 + rand() % 10; bh = 100 + rand() % 80; }
			else if (roll < 3)     { bw = 24 + rand() % 14; bh = 60 + rand() % 50; }
			else if (roll < 6)     { bw = 16 + rand() % 12; bh = 30 + rand() % 45; }
			else                   { bw = 20 + rand() % 10; bh = 18 + rand() % 20; }

			p.fillRect(x, h - bh, bw, bh, buildingColor);

			// 窗户（使用随机种子）
			srand(winSeed + x);
			QColor winOn("#303050");
			QColor winOff("#1d1d38");
			for (int wy = h - bh + 6; wy < h - 5; wy += 10) {
				for (int wx = x + 3; wx < x + bw - 3; wx += 7) {
					QColor wc = (rand() % 5 < 2) ? winOn : winOff;
					p.fillRect(wx, wy, 3, 4, wc);
				}
			}

			// 装饰：天线 / 尖顶（固定种子保证结构不变）
			srand(structSeed + x);
			if (bh > 80 && rand() % 3 == 0) {
				int antH = 8 + rand() % 14;
				p.fillRect(x + bw/2 - 1, h - bh - antH, 2, antH, QColor("#1c1c38"));
				p.fillRect(x + bw/2 - 2, h - bh - antH + rand() % 4, 4, 2, QColor("#FF4444"));
			} else if (bh > 40 && rand() % 4 == 0) {
				QPolygon roof;
				int apexH = 10 + rand() % 12;
				roof << QPoint(x + 2, h - bh) << QPoint(x + bw/2, h - bh - apexH) << QPoint(x + bw - 2, h - bh);
				p.drawPolygon(roof);
			}
			x += bw + 2;
		}
		p.end();
		return tile;
	};

	QPixmap newTile = makeTile();
	m_buildingTileA->setPixmap(newTile);
	m_buildingTileB->setPixmap(newTile);

	// 随机下次更新间隔 (2~3.5 秒)
	m_cityLightsTimer->setInterval(2200 + rand() % 1500);
}
