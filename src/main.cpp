#include <QApplication>
#include <QString>

#include "mainwindow.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    hemoview::MainWindow window;
    if (argc > 1) {
        window.openImage(QString::fromLocal8Bit(argv[1]));
    }
    window.show();
    return app.exec();
}
