#ifndef SCROLLINGBACKGROUND_H

#define SCROLLINGBACKGROUND_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QTimer>
#include <QVector>

/* 单层背景 */
struct BgLayer {
	QGraphicsPixmapItem* tileA = nullptr;
	QGraphicsPixmapItem* tileB = nullptr;
	qreal speedPxPerSec;  // 滚动速度
};

/* 多层视差滚动背景 */
class ScrollingBackground : public QObject {

	Q_OBJECT

public:
	explicit ScrollingBackground(QGraphicsScene *scene, int sceneWidth, int sceneHeight, QObject *parent = nullptr);

	void advance();

private:
	void buildSkyLayer(QGraphicsScene* scene, int w, int h);       // 0 天空：渐变深空+星星
	void buildCloudLayer(QGraphicsScene* scene, int w, int h);     // 1 云层：像素云朵漂移
	void buildMountainLayer(QGraphicsScene* scene, int w, int h);  // 2 远山：山脉剪影
	void buildHillLayer(QGraphicsScene* scene, int w, int h);      // 3 丘陵：近山过渡带+月亮
	void buildBuildingLayer(QGraphicsScene* scene, int w, int h);  // 4 建筑：城市剪影
	void buildNearLayer(QGraphicsScene* scene, int w, int h);      // 5 近景：网格线

	static constexpr qreal BASE_SPEED = 960.0 / 5.0;  // 基准速度 px/s
	static constexpr qreal SCREEN_WIDTH = 960.0;

	QVector<BgLayer> m_layers;
	int m_sceneWidth, m_sceneHeight;
	QGraphicsPixmapItem* m_moonItem = nullptr;  // 静态月亮（不随tile滚动）

	/* #10 城市灯光闪烁 */
	QTimer* m_cityLightsTimer = nullptr;
	QGraphicsPixmapItem* m_buildingTileA = nullptr;
	QGraphicsPixmapItem* m_buildingTileB = nullptr;
	void rebuildBuildingTiles();  // 重建建筑层 tile（窗口随机亮灭）
};

#endif
