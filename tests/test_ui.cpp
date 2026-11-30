// 端到端 UI 冒烟：离屏建主窗口 -> 打开样本 -> 触发“检测细胞”槽 -> 检查状态栏和覆盖物。
// 顺便存一张 build/ui_preview.png 预览。

#include <QApplication>
#include <QDir>
#include <QImage>
#include <QLabel>
#include <iostream>

#include "image_view.h"
#include "mainwindow.h"

namespace {
int g_failures = 0;
}  // namespace

#define CHECK(cond)                                                                        \
    do {                                                                                   \
        if (!(cond)) {                                                                     \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n";        \
            ++g_failures;                                                                  \
        }                                                                                  \
    } while (0)

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
#ifdef Q_OS_WIN
    // 离屏平台默认不带字体目录，界面文字会变成方块；指到系统字体就能正常渲染
    const QByteArray windir = qgetenv("WINDIR");
    if (!windir.isEmpty()) {
        qputenv("QT_QPA_FONTDIR", windir + "/Fonts");
    }
#endif
    QApplication app(argc, argv);

    const QString sample = "samples/sample_smear.png";
    QFileInfo info(sample);
    if (!info.exists()) {
        std::cout << "test_ui: 找不到 " << sample.toStdString() << "，跳过\n";
        return 0;
    }

    hemoview::MainWindow window;
    window.resize(900, 700);
    window.show();
    window.openImage(sample);
    app.processEvents();

    auto* label = window.findChild<QLabel*>();
    CHECK(label != nullptr);

    // 触发菜单里挂的私有槽（Q_OBJECT + private slots 才会进元对象）
    const bool invoked = QMetaObject::invokeMethod(&window, "detectCells", Qt::DirectConnection);
    CHECK(invoked);
    app.processEvents();

    if (label != nullptr) {
        std::cout << "状态栏: " << label->text().toStdString() << "\n";
        CHECK(label->text().contains("候选细胞"));
    }

    auto* view = window.findChild<hemoview::ImageView*>();
    CHECK(view != nullptr);
    if (view != nullptr) {
        CHECK(view->hasOverlays());
    }

    QDir().mkpath("build");
    QImage shot(window.size(), QImage::Format_ARGB32);
    shot.fill(Qt::black);
    static_cast<QWidget*>(&window)->render(&shot);
    if (!shot.save("build/ui_preview.png")) {
        std::cerr << "FAIL 无法写出 build/ui_preview.png\n";
        return 1;
    }

    if (g_failures != 0) {
        std::cerr << g_failures << " 处失败\n";
        return 1;
    }
    std::cout << "test_ui: 主窗口 + 检测菜单 + 覆盖物全部走通\n";
    return 0;
}
