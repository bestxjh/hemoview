#pragma once

#include <QMainWindow>
#include <QString>

class QLabel;

namespace hemoview {

class ImageView;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    /// 供命令行/测试用：直接打开一张图片。
    void openImage(const QString& path);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void openFile();
    void onZoomChanged(double zoom);

    /// 对当前图片跑一次细胞检测，并把结果画成覆盖物
    void detectCells();
    /// 清掉检测框
    void clearDetections();

private:
    void openPath(const QString& path);

    ImageView* m_view = nullptr;
    QLabel* m_info = nullptr;
    QString m_currentPath;  ///< 检测时要拿它重新读原图
};

}  // namespace hemoview
