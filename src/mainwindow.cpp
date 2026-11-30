#include "mainwindow.h"

#include <QAction>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QStatusBar>

#include "image_view.h"
#include "imaging/image_loader.h"

#ifdef HEMOVIEW_WITH_OPENCV
#include <opencv2/imgcodecs.hpp>

#include <vector>

#include "detection/cell_detector.h"
#endif

namespace hemoview {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("HemoView · 血涂片形态学分析工作站（骨架）");
    resize(1100, 760);
    setAcceptDrops(true);

    m_view = new ImageView(this);
    setCentralWidget(m_view);

    m_info = new QLabel("Ctrl+O 打开图片（PNG / TIFF / BMP / JPEG）", this);
    statusBar()->addWidget(m_info);

    auto* fileMenu = menuBar()->addMenu("文件(&F)");
    auto* openAction = fileMenu->addAction("打开图片(&O)...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);
    auto* quitAction = fileMenu->addAction("退出(&Q)");
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    auto* viewMenu = menuBar()->addMenu("视图(&V)");
    auto* fitAction = viewMenu->addAction("适应窗口(&F)");
    fitAction->setShortcut(QKeySequence("Ctrl+0"));
    connect(fitAction, &QAction::triggered, m_view, &ImageView::fitToWindow);

#ifdef HEMOVIEW_WITH_OPENCV
    auto* detectMenu = menuBar()->addMenu("检测(&D)");
    auto* detectAction = detectMenu->addAction("检测细胞(&C)");
    detectAction->setShortcut(QKeySequence("Ctrl+D"));
    connect(detectAction, &QAction::triggered, this, &MainWindow::detectCells);
    auto* clearAction = detectMenu->addAction("清除检测框(&X)");
    clearAction->setShortcut(QKeySequence("Ctrl+Shift+X"));
    connect(clearAction, &QAction::triggered, this, &MainWindow::clearDetections);
#endif

    connect(m_view, &ImageView::zoomChanged, this, &MainWindow::onZoomChanged);
}

void MainWindow::openImage(const QString& path) { openPath(path); }

void MainWindow::openFile() {
    const QString path = QFileDialog::getOpenFileName(
        this, "打开血涂片图像", QString(),
        "图像 (*.png *.tif *.tiff *.bmp *.jpg *.jpeg);;所有文件 (*)");
    if (!path.isEmpty()) {
        openPath(path);
    }
}

void MainWindow::openPath(const QString& path) {
    const ImageLoadResult result = loadImageFile(path);
    if (!result.ok()) {
        QMessageBox::warning(this, "打开失败", result.error);
        return;
    }

    m_currentPath = path;
    m_view->setImage(result.image);  // setImage 会把上一张图的检测框一起清掉

    const QFileInfo info(path);
    m_info->setText(QString("%1 ｜ %2×%3 ｜ 缩放 %4%")
                        .arg(info.fileName())
                        .arg(result.image.width())
                        .arg(result.image.height())
                        .arg(static_cast<int>(m_view->zoom() * 100)));
}

void MainWindow::detectCells() {
#ifdef HEMOVIEW_WITH_OPENCV
    if (m_currentPath.isEmpty()) {
        QMessageBox::information(this, "检测细胞", "先打开一张图片（Ctrl+O 或把图拖进来）。");
        return;
    }

    // 检测需要原始 Mat，所以按保存的路径重新读一遍（imread 不经过 QImage）
    const cv::Mat mat = cv::imread(m_currentPath.toStdString(), cv::IMREAD_UNCHANGED);
    if (mat.empty()) {
        QMessageBox::warning(this, "检测失败",
                             QString("OpenCV 读不到图片：%1").arg(m_currentPath));
        return;
    }

    // imread 的通道顺序：1=灰度，3=BGR，4=BGRA
    ColorOrder order = ColorOrder::BGR;
    if (mat.channels() == 1) {
        order = ColorOrder::Gray;
    } else if (mat.channels() == 4) {
        order = ColorOrder::BGRA;
    }

    QElapsedTimer timer;
    timer.start();
    const DetectionResult result = detectCellsEx(mat, order);
    const qint64 elapsedMs = timer.elapsed();

    if (!result.ok()) {
        QMessageBox::warning(this, "检测失败", QString::fromStdString(result.error));
        return;
    }

    std::vector<ImageView::Overlay> overlays;
    overlays.reserve(result.cells.size());
    for (const auto& cell : result.cells) {
        ImageView::Overlay overlay;
        overlay.box = QRectF(cell.box.x, cell.box.y, cell.box.width, cell.box.height);
        overlay.centroid = QPointF(cell.centroid.x, cell.centroid.y);
        overlays.push_back(overlay);
    }
    m_view->setOverlays(overlays);

    m_info->setText(QString("%1 ｜ 候选细胞 %2 个 ｜ 耗时 %3 ms")
                        .arg(QFileInfo(m_currentPath).fileName())
                        .arg(static_cast<int>(overlays.size()))
                        .arg(elapsedMs));
#else
    QMessageBox::information(this, "检测细胞",
                             "当前构建没有链接 OpenCV（用 build.cmd -NoOpenCV 编的），"
                             "检测功能不可用。");
#endif
}

void MainWindow::clearDetections() {
    m_view->clearOverlays();
    m_info->setText("检测框已清除");
}

void MainWindow::onZoomChanged(double zoom) {
    if (m_info->text().isEmpty()) return;
    // 只更新百分比后缀，文件名/尺寸由 openPath 维护
    const int pos = m_info->text().lastIndexOf("缩放 ");
    if (pos >= 0) {
        m_info->setText(m_info->text().left(pos) +
                        QString("缩放 %1%").arg(static_cast<int>(zoom * 100)));
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    const auto urls = event->mimeData()->urls();
    if (!urls.isEmpty()) {
        openPath(urls.first().toLocalFile());
        event->acceptProposedAction();
    }
}

}  // namespace hemoview
