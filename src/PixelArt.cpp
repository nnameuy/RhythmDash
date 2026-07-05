#include "PixelArt.h"
#include <QPainter>
#include <QHash>
#include <cstdlib>

/* ============================================================
 * #3 宝石像素图缓存（避免重复渲染同色同形宝石）
 * ============================================================ */
static QHash<QString, QPixmap> s_gemCache;

static QString gemCacheKey(const QColor& color, GemShape shape, int scale) {
	return QString("%1_%2_%3_%4_%5")
		.arg(color.red()).arg(color.green()).arg(color.blue())
		.arg(static_cast<int>(shape)).arg(scale);
}

QPixmap getCachedGemPixmap(const QColor& color, GemShape shape, int scale) {
	QString key = gemCacheKey(color, shape, scale);
	auto it = s_gemCache.find(key);
	if (it != s_gemCache.end()) return it.value();

	QPixmap pix = makeHitGemShape(color, shape, scale);
	s_gemCache[key] = pix;
	return pix;
}

void clearGemCache() {
	s_gemCache.clear();
}

QPixmap makePixmapFromGrid(const std::vector<std::vector<QRgb>>& grid, int scale) {
	if (grid.empty() || grid[0].empty()) return QPixmap();
	int rows = static_cast<int>(grid.size());
	int cols = static_cast<int>(grid[0].size());
	QPixmap pixmap(cols * scale, rows * scale);
	pixmap.fill(Qt::transparent);
	QPainter p(&pixmap);
	for (int r = 0; r < rows; r++) {
		for (int c = 0; c < cols; c++) {
			QRgb color = grid[r][c];
			if (qAlpha(color) == 0) continue;
			p.fillRect(c * scale, r * scale, scale, scale, QColor(color));
		}
	}
	p.end();
	return pixmap;
}

// ============================================================
// 像素星星 (8×8)
// ============================================================
QPixmap makePixelStar(const QColor& color, int scale) {
	using A = QRgb;
	constexpr QRgb T = 0x00000000; // 透明
	constexpr QRgb O = 0xFF333333; // 深色轮廓
	A C = color.rgba();
	std::vector<std::vector<QRgb>> grid = {
		{T, T, T, O, O, T, T, T},
		{T, T, O, C, C, O, T, T},
		{T, O, C, C, C, C, O, T},
		{O, C, C, C, C, C, C, O},
		{O, C, C, C, C, C, C, O},
		{T, O, C, C, C, C, O, T},
		{T, O, O, T, T, O, O, T},
		{O, T, T, T, T, T, T, O},
	};
	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 像素骷髅 (8×8)
// ============================================================
QPixmap makePixelSkull(const QColor& color, int scale) {
	using A = QRgb;
	constexpr QRgb T = 0x00000000;
	constexpr QRgb W = 0xFFFFFFFF; // 白色
	constexpr QRgb B = 0xFF000000; // 黑色
	A C = color.rgba();
	std::vector<std::vector<QRgb>> grid = {
		{T, T, C, C, C, C, T, T},
		{T, C, W, W, W, W, C, T},
		{C, W, B, W, W, B, W, C},
		{C, W, W, C, C, W, W, C},
		{C, C, W, W, W, W, C, C},
		{T, C, C, W, W, C, C, T},
		{T, T, C, C, C, C, T, T},
		{T, C, T, C, T, C, T, T},
	};
	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 障碍物像素图
// 每个 16×16 网格, scale=3 输出 48×48
// ============================================================
QPixmap makeEntityPixmap(const QString& type) {
	constexpr QRgb T = 0x00000000;
	constexpr int S = 3; // scale
	const int GRID = 16;

	auto solidRect = [&](QRgb fill, QRgb border,
		int left, int top, int width, int height) {
		std::vector<std::vector<QRgb>> g(GRID, std::vector<QRgb>(GRID, T));
		for (int r = top; r < top + height && r < GRID; r++) {
			for (int c = left; c < left + width && c < GRID; c++) {
				if (r == top || r == top + height - 1 || c == left || c == left + width - 1)
					g[r][c] = border;
				else
					g[r][c] = fill;
			}
		}
		return makePixmapFromGrid(g, S);
	};

	auto solidDiamond = [&](QRgb fill, QRgb border, int cx, int cy, int radius) {
		std::vector<std::vector<QRgb>> g(GRID, std::vector<QRgb>(GRID, T));
		for (int r = 0; r < GRID; r++) {
			for (int c = 0; c < GRID; c++) {
				int dist = std::abs(r - cy) + std::abs(c - cx);
				if (dist < radius)
					g[r][c] = (dist >= radius - 1) ? border : fill;
			}
		}
		return makePixmapFromGrid(g, S);
	};

	constexpr QRgb red    = 0xFFCC4444;
	constexpr QRgb dred   = 0xFF993333;
	constexpr QRgb green  = 0xFF44CC44;
	constexpr QRgb dgreen = 0xFF339933;
	constexpr QRgb yellow = 0xFFCCCC44;
	constexpr QRgb dyellow= 0xFF999933;
	constexpr QRgb purple = 0xFFCC44CC;
	constexpr QRgb dpurple= 0xFF993399;
	constexpr QRgb orange = 0xFFCC6644;
	constexpr QRgb dorange= 0xFF994433;
	constexpr QRgb cyan   = 0xFF44CCCC;
	constexpr QRgb dcyan  = 0xFF339999;

	if (type == "onset_kick")
		return solidRect(red, dred, 1, 5, 14, 6);        // 宽矮：地面障碍
	if (type == "onset_snare")
		return solidRect(green, dgreen, 4, 1, 8, 14);     // 高瘦：空中障碍
	if (type == "onset_hihat")
		return solidDiamond(yellow, dyellow, 8, 8, 5);    // 小菱形
	if (type == "onset_crash")
		return solidRect(purple, dpurple, 1, 1, 14, 14);  // 大方块
	if (type == "hold_bass")
		return solidRect(orange, dorange, 0, 4, 16, 8);   // 横向拉伸
	if (type == "hold_melody")
		return solidRect(cyan, dcyan, 4, 0, 8, 16);       // 纵向拉伸

	// fallback: 灰色方块
	return solidRect(0xFF888888, 0xFF666666, 3, 3, 10, 10);
}

// ============================================================
// 像素三角形（垂直渐变着色 + 偏斜 + 边缘增强）
// ============================================================
QPixmap makePixelTriangle(int baseWidth, int height, const QColor& color, bool pointingUp, int scale, double skew) {
	constexpr int GRID = 48;
	constexpr QRgb T = 0x00000000;

	// 四阶颜色：高光 / 主体 / 阴影 / 边框
	QRgb fill     = color.rgba();
	QRgb light    = color.lighter(130).rgba();   // 上部高光
	QRgb dark     = color.darker(130).rgba();    // 下部阴影
	QRgb edgeL    = color.lighter(160).rgba();   // 左边缘（受光）
	QRgb edgeR    = color.darker(160).rgba();    // 右边缘（背光）
	QRgb edgeBase = color.darker(150).rgba();    // 底边/顶边

	std::vector<std::vector<QRgb>> grid(GRID, std::vector<QRgb>(GRID, T));

	int gridCenter = GRID / 2;
	double halfBase = baseWidth / 2.0;
	// 钳制 skew 范围
	if (skew < -0.5) skew = -0.5;
	if (skew >  0.5) skew =  0.5;

	if (pointingUp) {
		// 尖朝上：底部大、顶部尖（地面障碍物）
		int apexRow = GRID - 1 - height;
		int baseRow = GRID - 1;

		for (int r = apexRow; r <= baseRow; r++) {
			double t = (double)(r - apexRow) / (double)(baseRow - apexRow);  // 0(尖)~1(底)
			int halfW = (int)(halfBase * t);
			// 偏斜：顶点偏离中心，线性插值
			int rowCenter = gridCenter + (int)(skew * halfBase * (1.0 - t));
			int left  = rowCenter - halfW;
			int right = rowCenter + halfW;

			for (int c = left; c <= right; c++) {
				if (c < 0 || c >= GRID) continue;
				bool isLeftEdge  = (c == left);
				bool isRightEdge = (c == right);
				bool isBaseEdge  = (r == baseRow);

				// 垂直渐变区域判定
				QRgb bodyColor;
				if (t < 0.28) {
					bodyColor = light;                          // 上部高光区
				} else if (t < 0.32) {
					bodyColor = ((r + c) % 2 == 0) ? light : fill;  // 过渡带抖动
				} else if (t < 0.68) {
					bodyColor = fill;                           // 中部主体
				} else if (t < 0.72) {
					bodyColor = ((r + c) % 2 == 0) ? fill : dark;   // 过渡带抖动
				} else {
					bodyColor = dark;                           // 下部阴影区
				}

				if (isBaseEdge)
					grid[r][c] = edgeBase;
				else if (isLeftEdge)
					grid[r][c] = edgeL;
				else if (isRightEdge)
					grid[r][c] = edgeR;
				else
					grid[r][c] = bodyColor;
			}
		}
	} else {
		// 尖朝下：顶部大、底部尖（天花板障碍物）
		int baseRow = 0;
		int apexRow = height - 1;

		for (int r = baseRow; r <= apexRow; r++) {
			// t: 0(顶部/底边宽) → 1(底部/尖端)
			double t = (double)(r - baseRow) / (double)(apexRow - baseRow);
			double widthT = 1.0 - t;  // 宽度比例：1→0
			int halfW = (int)(halfBase * widthT);
			int rowCenter = gridCenter + (int)(skew * halfBase * t);
			int left  = rowCenter - halfW;
			int right = rowCenter + halfW;

			for (int c = left; c <= right; c++) {
				if (c < 0 || c >= GRID) continue;
				bool isLeftEdge  = (c == left);
				bool isRightEdge = (c == right);
				bool isBaseEdge  = (r == baseRow);

				// 垂直渐变：顶(0)亮 → 底(1)暗
				QRgb bodyColor;
				if (t < 0.28) {
					bodyColor = light;
				} else if (t < 0.32) {
					bodyColor = ((r + c) % 2 == 0) ? light : fill;
				} else if (t < 0.68) {
					bodyColor = fill;
				} else if (t < 0.72) {
					bodyColor = ((r + c) % 2 == 0) ? fill : dark;
				} else {
					bodyColor = dark;
				}

				if (isBaseEdge)
					grid[r][c] = edgeBase;
				else if (isLeftEdge)
					grid[r][c] = edgeL;
				else if (isRightEdge)
					grid[r][c] = edgeR;
				else
					grid[r][c] = bodyColor;
			}
		}
	}

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 像素击打宝石（菱形 + 高光）
// ============================================================
QPixmap makeHitGem(const QColor& color, int scale) {
	constexpr int GRID = 16;
	constexpr QRgb T = 0x00000000;
	constexpr QRgb W = 0xFFFFFFFF;   // 白色高光

	QRgb fill = color.rgba();
	QColor lightColor = color.lighter(170);
	QRgb light = lightColor.rgba();
	QColor borderColor = color.darker(140);
	QRgb border = borderColor.rgba();

	std::vector<std::vector<QRgb>> grid(GRID, std::vector<QRgb>(GRID, T));

	int cx = GRID / 2;
	int cy = GRID / 2;

	for (int r = 0; r < GRID; r++) {
		for (int c = 0; c < GRID; c++) {
			int dist = std::abs(r - cy) + std::abs(c - cx);
			if (dist <= 6) {
				if (dist >= 5)
					grid[r][c] = border;
				else if (dist <= 1)
					grid[r][c] = W;        // 中心白色十字
				else if (dist == 2)
					grid[r][c] = light;     // 内圈亮色
				else
					grid[r][c] = fill;      // 主体色
			}
		}
	}

	// 八角星芒：在四个对角线方向添加额外像素
	int diagDist = 7;
	for (int d = 0; d < 4; d++) {
		int dx = (d == 0 || d == 3) ? 1 : -1;
		int dy = (d < 2) ? -1 : 1;
		int px = cx + dx * 7;
		int py = cy + dy * 7;
		if (px >= 0 && px < GRID && py >= 0 && py < GRID)
			grid[py][px] = border;

		// 第二圈星芒
		px = cx + dx * 5;
		py = cy + dy * 6;
		if (px >= 0 && px < GRID && py >= 0 && py < GRID)
			grid[py][px] = light;
		px = cx + dx * 6;
		py = cy + dy * 5;
		if (px >= 0 && px < GRID && py >= 0 && py < GRID)
			grid[py][px] = light;
	}

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 像素月亮（带环形山 + 月晕）
// ============================================================
QPixmap makePixelMoon(int diameterPx, int scale) {
	constexpr QRgb T = 0x00000000;
	constexpr QRgb H = 0xFFD0E8FF;   // 月面：冷青白（原暖黄）
	constexpr QRgb HC = 0xFFB0D4F0;  // 月面边缘：淡青蓝
	constexpr QRgb CR = 0xFF90B8D8;  // 环形山：暗青灰
	constexpr QRgb GL = 0x60C0D8F0;  // 月晕：青蓝半透明（alpha提升）

	// 网格需要容纳月球 + 月晕
	int gridSize = diameterPx + 6;  // 月晕留白
	std::vector<std::vector<QRgb>> grid(gridSize, std::vector<QRgb>(gridSize, T));

	int cx = gridSize / 2;
	int cy = gridSize / 2;
	double radius = diameterPx / 2.0;

	for (int r = 0; r < gridSize; r++) {
		for (int c = 0; c < gridSize; c++) {
			double dx = c - cx;
			double dy = r - cy;
			double dist = std::sqrt(dx * dx + dy * dy);

			// 月晕（外圈半透明）
			if (dist <= radius + 2.5 && dist > radius) {
				grid[r][c] = GL;
			}
			// 月面主体
			else if (dist <= radius) {
				bool isCrater = false;
				if (dist > radius * 0.2) {
					double craters[7][3] = {
						{-0.3, -0.2, 0.12},  {0.1, -0.35, 0.10},
						{0.25, -0.1, 0.11},  {-0.2, 0.15, 0.13},
						{0.0,  0.25, 0.09},  {0.2,  0.2,  0.08},
						{-0.35, 0.0, 0.07},
					};
					for (auto& crater : craters) {
						double cdx = (dx / (radius + 0.001)) - crater[0];
						double cdy = (dy / (radius + 0.001)) - crater[1];
						double cd = std::sqrt(cdx * cdx + cdy * cdy);
						if (cd < crater[2]) { isCrater = true; break; }
					}
				}
				grid[r][c] = isCrater ? CR : (dist > radius * 0.7 ? HC : H);
			}
		}
	}

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 像素云朵（经典积云造型：圆弧隆起 + 平底 + 边缘柔化）
// ============================================================
QPixmap makePixelCloud(int w, int h, int scale) {
	constexpr QRgb T = 0x00000000;
	constexpr QRgb C  = 0x90C8C4C4;  // 云体：暖灰半透明（比之前更亮更白）
	constexpr QRgb CE = 0x50A09898;  // 云边缘：暗灰低alpha，柔化边缘
	constexpr QRgb CH = 0xC0E0DCDC;  // 云高光：暖柔白

	std::vector<std::vector<QRgb>> grid(h, std::vector<QRgb>(w, T));

	// 积云造型：上方 3~4 个圆弧隆起 + 底部平坦
	struct Bump { double cx; double cy; double rx; double ry; };
	std::vector<Bump> bumps = {
		{0.22, 0.45, 0.24, 0.30},  // 左隆起
		{0.50, 0.30, 0.28, 0.35},  // 中央隆起（最高）
		{0.78, 0.43, 0.22, 0.28},  // 右隆起
		{0.36, 0.50, 0.13, 0.16},  // 左填充
		{0.64, 0.48, 0.13, 0.18},  // 右填充
	};

	const double flatBottom  = 0.68;  // 云底（平坦）
	const double leftExtent   = 0.06;  // 云体左边界
	const double rightExtent  = 0.94;  // 云体右边界

	for (int r = 0; r < h; r++) {
		for (int c = 0; c < w; c++) {
			double px = (double)c / w;
			double py = (double)r / h;

			// 检查是否在任何隆起内部
			bool inBump = false;
			double bestDist = 999.0;
			for (const auto& b : bumps) {
				double dx = (px - b.cx) / b.rx;
				double dy = (py - b.cy) / b.ry;
				double dist = std::sqrt(dx*dx + dy*dy);
				if (dist < bestDist) bestDist = dist;
				if (dist < 1.0) inBump = true;
			}

			// 云体：隆起下方、平底上方、左右边界内
			bool inBody = !inBump && py >= 0.15 && py < flatBottom
			              && px > leftExtent && px < rightExtent;

			if (!inBump && !inBody) continue;

			// 着色：中心高光 → 主体 → 边缘渐变柔化
			if (bestDist < 0.35)
				grid[r][c] = CH;
			else if (bestDist < 0.72)
				grid[r][c] = C;
			else if (bestDist < 0.92)
				grid[r][c] = CE;
			// bestDist >= 0.92：完全透明 → 边缘自动柔化消失
		}
	}

	return makePixmapFromGrid(grid, scale);
}


// ============================================================
// 像素垃圾桶图标（12×10 网格）
// ============================================================
QPixmap makePixelTrash(int scale) {
	constexpr int W = 12;
	constexpr int H = 10;
	constexpr QRgb T = 0x00000000;
	constexpr QRgb D = 0xFF444444;   // 暗色轮廓
	constexpr QRgb B = 0xFF666666;   // 主体灰
	constexpr QRgb L = 0xFF888888;   // 高光亮灰

	std::vector<std::vector<QRgb>> grid = {
		{T, T, T, D, D, D, D, D, D, T, T, T},  // row 0: 桶盖
		{T, T, D, L, D, L, D, L, D, L, D, T},  // row 1: 盖把手
		{T, D, D, D, D, D, D, D, D, D, D, T},  // row 2: 桶口
		{D, B, D, B, B, D, B, B, D, B, B, D},  // row 3: 桶身条纹
		{D, B, D, B, B, D, B, B, D, B, B, D},  // row 4
		{D, B, D, B, B, D, B, B, D, B, B, D},  // row 5
		{D, B, D, B, B, D, B, B, D, B, B, D},  // row 6
		{D, B, D, B, B, D, B, B, D, B, B, D},  // row 7
		{D, B, L, B, B, L, B, B, L, B, B, D},  // row 8: 下部高光
		{D, D, D, D, D, D, D, D, D, D, D, D},  // row 9: 桶底
	};

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 应用图标：Player 形象 32×32
// ============================================================
QPixmap makePlayerIcon() {
	constexpr QRgb T = 0x00000000;
	constexpr QRgb D = 0xFF333333;
	constexpr QRgb S = 0xFFFFCC99;
	constexpr QRgb W = 0xFFFFFFFF;
	constexpr QRgb B = 0xFF222222;
	constexpr QRgb H = 0xFF664422;

	const QRgb PIXEL_DATA[16][16] = {
		{T, T, T, T, T, T, D, D, D, D, T, T, T, T, T, T},
		{T, T, T, T, D, D, H, H, H, H, D, D, T, T, T, T},
		{T, T, T, D, H, H, H, H, H, H, H, H, D, T, T, T},
		{T, T, D, H, H, S, S, S, S, S, S, H, H, D, T, T},
		{T, D, H, H, S, S, S, S, S, S, S, S, H, H, D, T},
		{T, D, H, S, S, W, W, W, W, W, W, S, S, H, D, T},
		{D, H, H, S, W, B, W, W, W, W, B, W, S, H, H, D},
		{D, H, H, S, W, W, W, B, B, W, W, W, S, H, H, D},
		{D, H, S, S, W, W, W, W, W, W, W, W, S, S, H, D},
		{D, H, S, S, W, B, W, W, W, W, B, W, S, S, H, D},
		{T, D, H, S, S, W, W, W, W, W, W, S, S, H, D, T},
		{T, D, H, S, S, S, S, S, S, S, S, S, S, H, D, T},
		{T, T, D, H, H, S, S, S, S, S, S, H, H, D, T, T},
		{T, T, T, D, H, H, H, H, H, H, H, H, D, T, T, T},
		{T, T, T, T, D, D, H, H, H, H, D, D, T, T, T, T},
		{T, T, T, T, T, T, D, D, D, D, T, T, T, T, T, T},
	};

	constexpr int SCALE = 2;
	constexpr int SIZE = 16 * SCALE;
	QPixmap pixmap(SIZE, SIZE);
	pixmap.fill(Qt::transparent);
	QPainter p(&pixmap);
	for (int r = 0; r < 16; r++) {
		for (int c = 0; c < 16; c++) {
			QRgb color = PIXEL_DATA[r][c];
			if (qAlpha(color) == 0) continue;
			p.fillRect(c * SCALE, r * SCALE, SCALE, SCALE, QColor(color));
		}
	}
	p.end();
	return pixmap;
}

// ============================================================
// 像素击打宝石 — 方形（对角线定向）
// ============================================================
QPixmap makeHitGemSquare(const QColor& color, int scale) {
	constexpr int GRID = 16;
	constexpr QRgb T = 0x00000000;
	constexpr QRgb W = 0xFFFFFFFF;

	QRgb fill = color.rgba();
	QRgb border = color.darker(140).rgba();
	QRgb light = color.lighter(180).rgba();

	std::vector<std::vector<QRgb>> grid(GRID, std::vector<QRgb>(GRID, T));

	int margin = 3;
	for (int r = margin; r < GRID - margin; r++) {
		for (int c = margin; c < GRID - margin; c++) {
			bool isEdge = (r == margin || r == GRID - margin - 1
				|| c == margin || c == GRID - margin - 1);
			bool isInner = (r == margin + 1 || r == GRID - margin - 2
				|| c == margin + 1 || c == GRID - margin - 2);
			if (isEdge)
				grid[r][c] = border;
			else if (isInner)
				grid[r][c] = light;
			else
				grid[r][c] = fill;
		}
	}

	// 中心白色十字（2x2）
	grid[7][7] = W; grid[7][8] = W;
	grid[8][7] = W; grid[8][8] = W;

	// 四角星芒
	grid[margin][margin] = W;
	grid[margin][GRID - margin - 1] = W;
	grid[GRID - margin - 1][margin] = W;
	grid[GRID - margin - 1][GRID - margin - 1] = W;

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 像素击打宝石 — 六边形
// ============================================================
QPixmap makeHitGemHex(const QColor& color, int scale) {
	constexpr int GRID = 16;
	constexpr QRgb T = 0x00000000;
	constexpr QRgb W = 0xFFFFFFFF;

	QRgb fill = color.rgba();
	QRgb border = color.darker(140).rgba();
	QRgb light = color.lighter(180).rgba();

	std::vector<std::vector<QRgb>> grid(GRID, std::vector<QRgb>(GRID, T));

	int cx = GRID / 2;
	int cy = GRID / 2;

	for (int r = 0; r < GRID; r++) {
		for (int c = 0; c < GRID; c++) {
			// 六边形检测：使用轴向距离近似
			int dx = c - cx;
			int dy = r - cy;
			// 六边形：|dx| + |dy| 菱形基础上，对角线方向更短
			int manh = std::abs(dx) + std::abs(dy);
			int diag = std::max(std::abs(dx), std::abs(dy));
			int hexDist = (manh + diag) / 2;  // 混合距离 = 六边形近似
			if (hexDist <= 6) {
				if (hexDist >= 5)
					grid[r][c] = border;
				else if (hexDist <= 1)
					grid[r][c] = W;
				else if (hexDist == 2)
					grid[r][c] = light;
				else
					grid[r][c] = fill;
			}
		}
	}

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 像素击打宝石 — 四角星芒
// ============================================================
QPixmap makeHitGemStar(const QColor& color, int scale) {
	constexpr int GRID = 16;
	constexpr QRgb T = 0x00000000;
	constexpr QRgb W = 0xFFFFFFFF;

	QRgb fill = color.rgba();
	QRgb border = color.darker(140).rgba();
	QRgb light = color.lighter(180).rgba();

	std::vector<std::vector<QRgb>> grid(GRID, std::vector<QRgb>(GRID, T));

	int cx = GRID / 2;
	int cy = GRID / 2;

	for (int r = 0; r < GRID; r++) {
		for (int c = 0; c < GRID; c++) {
			int dx = std::abs(c - cx);
			int dy = std::abs(r - cy);

			// 四角星：十字臂 + 对角线臂
			bool inCross = (dx <= 2 && dy <= 6) || (dy <= 2 && dx <= 6);
			bool inDiag = (dx <= 5 && dy <= 5 && std::abs(dx - dy) <= 2);

			if (inCross || inDiag) {
				int starDist = std::min(
					std::max(dx, dy),
					std::abs(dx - dy) + std::min(dx, dy) / 2
				);
				// 简化：使用最大距离作为层次
				int layer = std::max(dx, dy);
				if (layer <= 1)
					grid[r][c] = W;
				else if (layer <= 2)
					grid[r][c] = light;
				else if (dx > 4 || dy > 4 || (std::abs(dx - dy) > 2 && dx > 2 && dy > 2))
					grid[r][c] = border;
				else if (dx <= 4 && dy <= 4)
					grid[r][c] = fill;
				else
					grid[r][c] = border;
			}
		}
	}

	return makePixmapFromGrid(grid, scale);
}

// ============================================================
// 宝石分发器：根据形状类型生成对应宝石
// ============================================================
QPixmap makeHitGemShape(const QColor& color, GemShape shape, int scale) {
	switch (shape) {
		case GemShape::Diamond:  return makeHitGem(color, scale);
		case GemShape::Square:   return makeHitGemSquare(color, scale);
		case GemShape::Hexagon:  return makeHitGemHex(color, scale);
		case GemShape::Star:     return makeHitGemStar(color, scale);
		default:                 return makeHitGem(color, scale);
	}
}

// ============================================================
// 科技风霓虹配色映射
// ============================================================
QColor sciFiNeonColor(const QString& type) {
	if (type == "onset_kick")      return QColor("#FF3355");
	if (type == "hold_bass")       return QColor("#FF6633");
	if (type == "onset_snare")     return QColor("#00EEFF");
	if (type == "onset_hihat")     return QColor("#CCFF00");
	if (type == "onset_crash")     return QColor("#FF44FF");
	if (type == "hold_melody")     return QColor("#00FF66");
	return QColor("#00FFFF");
}

QColor sciFiCoreColor(const QString& type) {
	if (type == "onset_kick")      return QColor("#1A0005");
	if (type == "hold_bass")       return QColor("#1A0800");
	if (type == "onset_snare")     return QColor("#001015");
	if (type == "onset_hihat")     return QColor("#0F1400");
	if (type == "onset_crash")     return QColor("#150015");
	if (type == "hold_melody")     return QColor("#001A08");
	return QColor("#001010");
}

// ============================================================
// 科技风霓虹三角（48×48 网格）
// 三层设计：霓虹发光边框 + CRT 扫描线 + 能量核心
// ============================================================
QPixmap makePixelTriangleSciFi(int baseWidth, int height,
	const QColor& neonColor, const QColor& coreColor,
	bool pointingUp, int scale, double skew)
{
	constexpr int GRID = 48;
	constexpr QRgb T = 0x00000000;

	QRgb neon  = neonColor.rgba();
	QRgb neonBright = neonColor.lighter(160).rgba();
	QRgb neonDim   = neonColor.darker(130).rgba();
	QRgb core   = coreColor.rgba();
	QRgb coreBright = coreColor.lighter(140).rgba();
	QRgb white  = 0xFFFFFFFF;

	std::vector<std::vector<QRgb>> grid(GRID, std::vector<QRgb>(GRID, T));

	int gridCenter = GRID / 2;
	double halfBase = baseWidth / 2.0;
	if (skew < -0.5) skew = -0.5;
	if (skew >  0.5) skew =  0.5;

	// 计算三角几何中心（用于能量核心定位）
	int geomCY;

	if (pointingUp) {
		int apexRow = GRID - 1 - height;
		int baseRow = GRID - 1;
		geomCY = (apexRow + baseRow) / 2;

		for (int r = apexRow; r <= baseRow; r++) {
			double t = (double)(r - apexRow) / (double)(baseRow - apexRow);
			int halfW = (int)(halfBase * t);
			int rowCenter = gridCenter + (int)(skew * halfBase * (1.0 - t));
			int left  = rowCenter - halfW;
			int right = rowCenter + halfW;

			for (int c = left; c <= right; c++) {
				if (c < 0 || c >= GRID) continue;
				bool isEdge  = (c == left || c == right);
				bool isEdge2 = (c == left + 1 || c == right - 1);
				bool isBase  = (r == baseRow);

				// 能量核心：距几何中心 3px 内
				bool isCore = (std::abs(r - geomCY) <= 2 && std::abs(c - gridCenter) <= 2);

				// CRT 扫描线：每 4 行变暗
				bool isScanLine = (r % 4 == 0);

				if (isCore) {
					// 中心 1px 纯白
					if (std::abs(r - geomCY) <= 1 && std::abs(c - gridCenter) <= 1)
						grid[r][c] = white;
					else
						grid[r][c] = neonBright;
				} else if (isEdge) {
					// 霓虹边框：2px 宽（外圈亮、内圈稍暗）
					grid[r][c] = neonBright;
				} else if (isEdge2) {
					grid[r][c] = neon;
				} else if (isBase) {
					grid[r][c] = neon;
				} else if (isScanLine) {
					// 扫描线：稍暗的核心色
					grid[r][c] = core;
				} else {
					// 主体：扫描线之间稍亮
					grid[r][c] = coreBright;
				}
			}
		}
	} else {
		// 尖朝下（天花板三角）
		int baseRow = 0;
		int apexRow = height - 1;
		geomCY = (baseRow + apexRow) / 2;

		for (int r = baseRow; r <= apexRow; r++) {
			double t = (double)(r - baseRow) / (double)(apexRow - baseRow);
			double widthT = 1.0 - t;
			int halfW = (int)(halfBase * widthT);
			int rowCenter = gridCenter + (int)(skew * halfBase * t);
			int left  = rowCenter - halfW;
			int right = rowCenter + halfW;

			for (int c = left; c <= right; c++) {
				if (c < 0 || c >= GRID) continue;
				bool isEdge  = (c == left || c == right);
				bool isEdge2 = (c == left + 1 || c == right - 1);
				bool isBase  = (r == baseRow);
				bool isCore  = (std::abs(r - geomCY) <= 2 && std::abs(c - gridCenter) <= 2);
				bool isScanLine = (r % 4 == 0);

				if (isCore) {
					if (std::abs(r - geomCY) <= 1 && std::abs(c - gridCenter) <= 1)
						grid[r][c] = white;
					else
						grid[r][c] = neonBright;
				} else if (isEdge) {
					grid[r][c] = neonBright;
				} else if (isEdge2) {
					grid[r][c] = neon;
				} else if (isBase) {
					grid[r][c] = neon;
				} else if (isScanLine) {
					grid[r][c] = core;
				} else {
					grid[r][c] = coreBright;
				}
			}
		}
	}

	return makePixmapFromGrid(grid, scale);
}

