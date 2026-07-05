#ifndef PIXELART_H
#define PIXELART_H

#include <QPixmap>
#include <QColor>
#include <QString>
#include <QHash>
#include <vector>

// 将二维像素网格渲染为放大后的QPixmap
// grid: 16x16 的 QRgb 颜色表（0x00000000 = 透明）
// scale: 每个像素放大倍数
QPixmap makePixmapFromGrid(const std::vector<std::vector<QRgb>>& grid, int scale);

// 像素星星图标 (8x8 网格)
QPixmap makePixelStar(const QColor& color, int scale = 4);

// 像素骷髅图标 (8x8 网格)
QPixmap makePixelSkull(const QColor& color, int scale = 4);

// 根据实体类型返回对应的像素障碍物图
QPixmap makeEntityPixmap(const QString& type);

// ============================================================
// 像素等腰三角形（48×48 网格, scale 倍放大）
// baseWidth: 底边宽度(格)  height: 高度(格)
// pointingUp: true=尖朝上(地面障碍物) false=尖朝下(天花板障碍物)
// skew: 顶点水平偏移(-0.5~0.5, 默认0=等腰, 正值顶点右偏)
// ============================================================
QPixmap makePixelTriangle(int baseWidth, int height, const QColor& color, bool pointingUp, int scale = 3, double skew = 0.0);

	// 科技风霓虹三角（霓虹边框 + 扫描线 + 能量核心）
	QPixmap makePixelTriangleSciFi(int baseWidth, int height,
		const QColor& neonColor, const QColor& coreColor,
		bool pointingUp, int scale = 6, double skew = 0.0);
	QColor sciFiNeonColor(const QString& type);
	QColor sciFiCoreColor(const QString& type);

// ============================================================
// 像素击打宝石（16×16 网格, scale 倍放大）
// 菱形 + 白色高光 + 深色边框
// ============================================================
QPixmap makeHitGem(const QColor& color, int scale = 3);

	// 宝石形状类型
	enum class GemShape { Diamond = 0, Square = 1, Hexagon = 2, Star = 3, Count = 4 };
	QPixmap makeHitGemShape(const QColor& color, GemShape shape, int scale = 3);
	QPixmap makeHitGemSquare(const QColor& color, int scale = 3);
	QPixmap makeHitGemHex(const QColor& color, int scale = 3);
	QPixmap makeHitGemStar(const QColor& color, int scale = 3);

// 像素月亮（带环形山和月晕）
QPixmap makePixelMoon(int diameterPx, int scale = 3);

// 像素云朵（不规则椭圆 blob，尺寸 w×h 格）
QPixmap makePixelCloud(int w, int h, int scale = 3);

// 像素垃圾桶图标（12×10 网格）
QPixmap makePixelTrash(int scale = 2);

// 应用程序图标（基于 Player 像素形象，32×32）
QPixmap makePlayerIcon();

// #3 像素图缓存：避免重复渲染同色同形宝石
QPixmap getCachedGemPixmap(const QColor& color, GemShape shape, int scale);
void clearGemCache();

#endif
