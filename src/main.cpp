#include <QApplication>
#include <QMainWindow>
#include <QFontDatabase>
#include <QDir>
#include "MainWindow.h"
int main(int argc, char* argv[]) {
	QApplication app(argc, argv);
	// 加载像素字体
	QString fontPath = QDir::cleanPath(QApplication::applicationDirPath() + "/../../../assets/fonts/PressStart2P-Regular.ttf");
	int fontId = QFontDatabase::addApplicationFont(fontPath);
	if (fontId != -1) {
		QString family = QFontDatabase::applicationFontFamilies(fontId).at(0);
		QFont pixelFont(family, 10);
		app.setFont(pixelFont);
	}
	MainWindow window;
	window.show();
	return app.exec();
}
