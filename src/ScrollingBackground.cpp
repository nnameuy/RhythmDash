#include "ScrollingBackground.h"
#include "PixelArt.h"
#include <QPainter>
#include <QLinearGradient>
#include <QGraphicsScene>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <utility>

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
	QPixmap moon = makePixelMoon(52, 2);
	m_moonItem = new QGraphicsPixmapItem(moon);
	m_moonItem->setPos(sceneWidth - 230, 14);
	m_moonItem->setZValue(-2.7);  // 远山(-3) < 月亮 < 丘陵(-2.5)
	scene->addItem(m_moonItem);

	// 城市灯光闪烁定时器（每 2~3.5 秒更新）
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
	grad.setColorAt(0.4, QColor("#0c0c30"));
	grad.setColorAt(0.6, QColor("#101035"));
	grad.setColorAt(1.0, QColor("#151540"));
	QPainter p(&tile);
	p.fillRect(0, 0, w, h, grad);

	// ===== 银河 =====
	// 淡色光晕（沿对角线分布的数个半透明椭圆，模拟银河辉光）
	{
		QColor glowC(120, 100, 200, 5);
		p.setPen(Qt::NoPen);
		p.setBrush(glowC);
		p.drawEllipse(QPoint(180, 60),  160, 55);
		p.drawEllipse(QPoint(380, 190), 190, 65);
		p.drawEllipse(QPoint(580, 320), 150, 55);
		p.drawEllipse(QPoint(800, 460), 130, 42);
		p.setBrush(QColor(140, 120, 220, 4));
		p.drawEllipse(QPoint(280, 120), 200, 70);
		p.drawEllipse(QPoint(680, 390), 170, 60);
	}

	// 银河密集小星（沿对角线带状分布，300 颗，蓝/紫/白色，小尺寸）
	{
		for (int i = 0; i < 300; i++) {
			float t = (float)rand() / (float)RAND_MAX;  // 沿对角线进度
			int cx = 40 + (int)(t * w);                   // 中心线 x
			int cy = -30 + (int)(t * (h + 60));            // 中心线 y
			int sx = cx + (rand() % 160) - 80;             // 随机偏移（带状宽度）
			int sy = cy + (rand() % 70) - 35;
			if (sx < 0 || sx >= w || sy < 0 || sy >= h) continue;

			// 蓝/紫/白色调，远离中心线则偏淡
			int dist = abs(cx - sx) + abs(cy - sy);
			int alpha = 40 + rand() % 100 - dist / 3;
			if (alpha < 15) alpha = 15;
			int blue  = 190 + rand() % 66;
			int red   = blue - 50 - rand() % 40;
			int green = blue - 30 - rand() % 30;
			QColor sc(red, green, blue, alpha);

			int size = (rand() % 10 == 0) ? 2 : 1;
			p.fillRect(sx, sy, size, size, sc);
		}
	}

	// 银河亮星（十字星芒，15 颗，沿银河带分布）
	{
		for (int i = 0; i < 15; i++) {
			float t = 0.08f + (float)rand() / (float)RAND_MAX * 0.84f;
			int cx = 40 + (int)(t * w);
			int cy = -30 + (int)(t * (h + 60));
			int sx = cx + (rand() % 60) - 30;
			int sy = cy + (rand() % 20) - 10;
			if (sx < 2 || sx >= w - 2 || sy < 2 || sy >= h - 2) continue;

			QColor crossC(200, 210, 255, 140 + rand() % 80);
			int sz = 2 + rand() % 3;
			p.fillRect(sx, sy - sz, 1, sz * 2 + 1, crossC);  // 竖线
			p.fillRect(sx - sz, sy, sz * 2 + 1, 1, crossC);  // 横线
		}
	}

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

	QPixmap cloud4 = makePixelCloud(16, 8, 3);  //  48x24 px（小云）
	QPixmap cloud5 = makePixelCloud(18, 10, 3);  //  54x30 px（小云）
	p.drawPixmap(200, 30, cloud1);  // 128x64 px — 左侧大云
	p.drawPixmap(480, 50, cloud2);  //  96x48 px — 中间中云
	p.drawPixmap(740, 35, cloud3);  //  80x40 px — 右侧小云
	p.drawPixmap(60, 55, cloud4);   //  48x24 px — 左侧小云
	p.drawPixmap(580, 22, cloud5);  //  54x30 px — 中间高小云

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

	// 像素柱状山：用竖条矩形替代光滑椭圆，与像素美术风格统一

	// 辅助 lambda：生成随机山峰位置和高度
	auto genPeaks = [&](int w, int minSpacing, int maxSpacing, int minH, int maxH) {
		std::vector<std::pair<int,int>> peaks;
		for (int x = -minSpacing; x < w + maxSpacing * 2; ) {
			int pkH = minH + rand() % (maxH - minH);
			peaks.push_back({x, pkH});
			x += minSpacing + rand() % (maxSpacing - minSpacing + 1);
		}
		return peaks;
	};

	// 辅助 lambda：在相邻两峰之间用竖条矩形填充
	auto fillBetweenPeaks = [&](int x1, int h1, int x2, int h2, int colW, const QColor& color,
	                             bool snowCap, int snowMinH) {
		for (int x = x1; x < x2; x += colW) {
			float t = (float)(x - x1) / (float)(x2 - x1 + 1);
			float st = (1.0f - std::cos(t * 3.14159265f)) / 2.0f;  // 余弦平滑插值
			int hCur = h1 + (int)((h2 - h1) * st) + (rand() % 5 - 2);  // ±2px 随机抖动
			if (hCur < 6) hCur = 6;
			p.fillRect(x, h - hCur, colW, hCur, color);
			// 高于雪线的峰顶偶尔加雪冠
			if (snowCap && hCur > snowMinH && rand() % 4 == 0) {
				int capH = 2 + rand() % 3;
				p.fillRect(x, h - hCur, colW, capH, QColor("#D0D8F0"));
			}
		}
	};

	// --- 远山：暗蓝黑，宽柱 (8px)，低矮 ---
	{
		QColor farMnt("#101030");
		auto peaks = genPeaks(w, 80, 120, 40, 80);
		for (size_t i = 0; i + 1 < peaks.size(); i++) {
			fillBetweenPeaks(peaks[i].first, peaks[i].second,
			                 peaks[i+1].first, peaks[i+1].second,
			                 8, farMnt, false, 0);
		}
	}

	// --- 中山：深蓝紫，中柱 (6px)，较高 ---
	{
		QColor midMnt("#181840");
		auto peaks = genPeaks(w, 60, 90, 70, 130);
		for (size_t i = 0; i + 1 < peaks.size(); i++) {
			fillBetweenPeaks(peaks[i].first, peaks[i].second,
			                 peaks[i+1].first, peaks[i+1].second,
			                 6, midMnt, true, 110);
		}
	}

	// --- 近山：稍亮蓝紫，窄柱 (4px)，中等 ---
	{
		QColor nearMnt("#202050");
		auto peaks = genPeaks(w, 50, 80, 55, 110);
		for (size_t i = 0; i + 1 < peaks.size(); i++) {
			fillBetweenPeaks(peaks[i].first, peaks[i].second,
			                 peaks[i+1].first, peaks[i+1].second,
			                 4, nearMnt, false, 0);
		}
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

	// 像素柱状丘陵（单层，介于远山和建筑之间）
	{
		QColor hillColor("#181838");
		p.setBrush(hillColor);

		// 生成随机山峰
		std::vector<std::pair<int,int>> peaks;
		for (int x = -40; x < w + 80; ) {
			int pkH = 35 + rand() % 50;
			peaks.push_back({x, pkH});
			x += 50 + rand() % 60;
		}

		// 山峰之间用竖条矩形填充（列宽 5px）
		for (size_t i = 0; i + 1 < peaks.size(); i++) {
			int x1 = peaks[i].first, h1 = peaks[i].second;
			int x2 = peaks[i+1].first, h2 = peaks[i+1].second;
			for (int x = x1; x < x2; x += 5) {
				float t = (float)(x - x1) / (float)(x2 - x1 + 1);
				float st = (1.0f - std::cos(t * 3.14159265f)) / 2.0f;
				int hCur = h1 + (int)((h2 - h1) * st) + (rand() % 5 - 2);
				if (hCur < 5) hCur = 5;
				p.fillRect(x, h - hCur, 5, hCur, hillColor);
				// 散布小灌木（峰谷处随机点缀）
				if (rand() % 8 == 0) {
					int bushH = 3 + rand() % 5;
					p.fillRect(x + 1, h - hCur - bushH, 3, bushH, QColor("#141430"));
				}
			}
		}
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
			bw = 22 + rand() % 14;
			bh = 140 + rand() % 100;  // 摩天楼 140~240
		} else if (roll < 3) {
			bw = 28 + rand() % 17;
			bh = 85 + rand() % 65;   // 中高楼 85~150
		} else if (roll < 6) {
			bw = 20 + rand() % 14;
			bh = 45 + rand() % 55;   // 普通楼 45~100
		} else {
			bw = 24 + rand() % 12;
			bh = 25 + rand() % 30;   // 矮楼 25~55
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

		x += bw + 1;  // 建筑间距 1px
	}

	// 城市光污染辉光（淡橙色渐变，模拟城市灯光照亮天空）
	QLinearGradient glow(0, h - 240, 0, h);
	glow.setColorAt(0.0, QColor(255, 140, 60, 0));
	glow.setColorAt(1.0, QColor(255, 140, 60, 15));
	p.fillRect(0, h - 240, w, 240, glow);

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

	// 保存建筑层 tile 引用，用于灯光闪烁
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

// 每帧推进所有图层（视差滚动）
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

// 重建建筑层 tile —— 随机切换窗口灯光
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
			if (roll == 0)         { bw = 22 + rand() % 14; bh = 140 + rand() % 100; }
			else if (roll < 3)     { bw = 28 + rand() % 17; bh = 85 + rand() % 65; }
			else if (roll < 6)     { bw = 20 + rand() % 14; bh = 45 + rand() % 55; }
			else                   { bw = 24 + rand() % 12; bh = 25 + rand() % 30; }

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
