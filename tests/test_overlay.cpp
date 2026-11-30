// 覆盖物（检测框）冒烟测试：离屏渲染 ImageView + 检测框，存一张 PNG 方便肉眼检查。
// 样本不存在时跳过。

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <iostream>
#include <vector>

#include <opencv2/imgcodecs.hpp>

#include "detection/cell_detector.h"
#include "image_view.h"
#include "imaging/image_loader.h"

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");  // 不弹窗（插件由 CMake 拷到 build/platforms）
    QApplication app(argc, argv);

    const QString sample = "samples/sample_smear.png";
    const hemoview::ImageLoadResult loaded = hemoview::loadImageFile(sample);
    if (!loaded.ok()) {
        std::cout << "test_overlay: 找不到 " << sample.toStdString() << "，跳过\n";
        return 0;
    }

    const cv::Mat mat = cv::imread(sample.toStdString(), cv::IMREAD_UNCHANGED);
    if (mat.empty()) {
        std::cout << "test_overlay: OpenCV 读不到样本，跳过\n";
        return 0;
    }

    hemoview::ColorOrder order = hemoview::ColorOrder::BGR;
    if (mat.channels() == 1) {
        order = hemoview::ColorOrder::Gray;
    } else if (mat.channels() == 4) {
        order = hemoview::ColorOrder::BGRA;
    }
    const hemoview::DetectionResult result = hemoview::detectCellsEx(mat, order);
    if (!result.ok()) {
        std::cerr << "FAIL detectCellsEx: " << result.error << "\n";
        return 1;
    }

    hemoview::ImageView view;
    view.resize(900, 700);
    view.show();
    view.setImage(loaded.image);
    app.processEvents();

    std::vector<hemoview::ImageView::Overlay> overlays;
    overlays.reserve(result.cells.size());
    for (const auto& cell : result.cells) {
        hemoview::ImageView::Overlay overlay;
        overlay.box = QRectF(cell.box.x, cell.box.y, cell.box.width, cell.box.height);
        overlay.centroid = QPointF(cell.centroid.x, cell.centroid.y);
        overlays.push_back(overlay);
    }
    view.setOverlays(overlays);
    app.processEvents();

    QImage shot(view.size(), QImage::Format_ARGB32);
    shot.fill(Qt::black);
    // QGraphicsView::render 只画场景内容，这里要的是整个控件（含背景），走 QWidget::render
    static_cast<QWidget*>(&view)->render(&shot);

    QDir().mkpath("build");
    const QString out = "build/overlay_preview.png";
    if (!shot.save(out)) {
        std::cerr << "FAIL 无法写出 " << out.toStdString() << "\n";
        return 1;
    }

    if (overlays.size() != result.cells.size()) {
        std::cerr << "FAIL 覆盖物数量不一致\n";
        return 1;
    }

    std::cout << "test_overlay: 画了 " << overlays.size() << " 个框，预览图 " << out.toStdString()
              << "\n";
    return 0;
}
