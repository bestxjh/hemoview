#include "imaging/image_loader.h"

#ifdef HEMOVIEW_WITH_OPENCV
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#endif

namespace hemoview {

#ifdef HEMOVIEW_WITH_OPENCV
namespace {

// 把 OpenCV 的 Mat 转成 Qt 能显示的 QImage（.copy() 保证不依赖 Mat 的生命周期）
QImage matToQImage(const cv::Mat& mat) {
    if (mat.empty()) {
        return {};
    }

    switch (mat.type()) {
        case CV_8UC1:
            return QImage(mat.data, mat.cols, mat.rows, static_cast<int>(mat.step),
                          QImage::Format_Grayscale8)
                .copy();
        case CV_8UC3:
            return QImage(mat.data, mat.cols, mat.rows, static_cast<int>(mat.step),
                          QImage::Format_BGR888)
                .copy();
        case CV_8UC4:
            return QImage(mat.data, mat.cols, mat.rows, static_cast<int>(mat.step),
                          QImage::Format_ARGB32)
                .copy();
        default: {
            // 16U/32F 等先压到 8U，再把通道数规整成 3 通道 BGR
            cv::Mat converted;
            if (mat.depth() == CV_16U) {
                mat.convertTo(converted, CV_8U, 1.0 / 256.0);
            } else {
                mat.convertTo(converted, CV_8U);
            }

            if (converted.channels() == 1) {
                cv::cvtColor(converted, converted, cv::COLOR_GRAY2BGR);
            } else if (converted.channels() == 4) {
                cv::cvtColor(converted, converted, cv::COLOR_BGRA2BGR);
            }

            return QImage(converted.data, converted.cols, converted.rows,
                          static_cast<int>(converted.step), QImage::Format_BGR888)
                .copy();
        }
    }
}

}  // namespace
#endif

ImageLoadResult loadImageFile(const QString& path) {
    ImageLoadResult result;

#ifdef HEMOVIEW_WITH_OPENCV
    const cv::Mat mat = cv::imread(path.toStdString(), cv::IMREAD_UNCHANGED);
    if (mat.empty()) {
        result.error = QString("OpenCV 读不到图片：%1").arg(path);
        return result;
    }
    result.image = matToQImage(mat);
#else
    result.image = QImage(path);
#endif

    if (result.image.isNull()) {
        result.error = QString("读不到图片（Qt 解码失败）：%1").arg(path);
    }
    return result;
}

}  // namespace hemoview
