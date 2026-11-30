#include "detection/cell_detector.h"

#include <algorithm>
#include <utility>

#include <opencv2/imgproc.hpp>

namespace hemoview {
namespace {

//// 二值 mask 的中间结果：失败时 mask 为空、error 带上下文
struct MaskResult {
    cv::Mat mask;
    std::string error;
    explicit operator bool() const noexcept { return !mask.empty(); }
};

std::string describe(const cv::Mat& image) {
    return "type=" + std::to_string(image.type()) +
           " channels=" + std::to_string(image.channels()) +
           " depth=" + std::to_string(image.depth());
}

//// 灰度 --> 高斯模糊 --> 反相 Otsu 二值化 --> 开运算去噪
/// 只接收 8UC1；失败返回 error，不抛异常
MaskResult makeBinaryMask(const cv::Mat& gray, const DetectionParams& params) {
    if (gray.empty()) {
        return {{}, "makeBinaryMask: empty gray image"};
    }
    if (gray.type() != CV_8UC1) {
        return {{}, "makeBinaryMask: expect CV_8UC1, got " + describe(gray)};
    }

    int kernel = params.blurKernel;
    if (kernel < 1) {
        kernel = 1;
    }
    if (kernel % 2 == 0) {
        ++kernel;  // GaussianBlur 要求奇数核
    }

    try {
        // 磨皮去噪：血涂片图像里有很多环境导致的噪声
        cv::Mat blurred;
        cv::GaussianBlur(gray, blurred, cv::Size(kernel, kernel), 0);

        cv::Mat binary;
        // 血涂片：细胞核深、背景浅，我们要的目标要变成白色 -> 反相 + Otsu
        cv::threshold(blurred, binary, 0, 255,
                      cv::THRESH_BINARY_INV | cv::THRESH_OTSU);

        // 开运算去掉轮廓噪点
        cv::Mat mask;
        cv::morphologyEx(binary, mask, cv::MORPH_OPEN,
                         cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));
        return {mask, {}};
    } catch (const cv::Exception& e) {
        return {{}, std::string("makeBinaryMask: ") + e.what()};
    }
}

}  // namespace

GrayResult toGray8(const cv::Mat& image, ColorOrder order) {
    if (image.empty()) {
        return {{}, "toGray8: empty image"};
    }
    if (image.depth() != CV_8U) {
        return {{}, "toGray8: expect CV_8U, got " + describe(image)};
    }

    try {
        cv::Mat gray;
        switch (order) {
            case ColorOrder::Gray:
                if (image.channels() != 1) {
                    return {{}, "toGray8: order=Gray but " + describe(image)};
                }
                return {image, {}};

            case ColorOrder::BGR:
                if (image.channels() != 3) {
                    return {{}, "toGray8: order=BGR but " + describe(image)};
                }
                cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
                break;

            case ColorOrder::RGB:
                if (image.channels() != 3) {
                    return {{}, "toGray8: order=RGB but " + describe(image)};
                }
                cv::cvtColor(image, gray, cv::COLOR_RGB2GRAY);
                break;

            case ColorOrder::BGRA:
                if (image.channels() != 4) {
                    return {{}, "toGray8: order=BGRA but " + describe(image)};
                }
                // 忽略 alpha；透明背景的图请调用方先按白/黑底合成
                cv::cvtColor(image, gray, cv::COLOR_BGRA2GRAY);
                break;

            case ColorOrder::RGBA:
                if (image.channels() != 4) {
                    return {{}, "toGray8: order=RGBA but " + describe(image)};
                }
                cv::cvtColor(image, gray, cv::COLOR_RGBA2GRAY);
                break;

            default:
                return {{}, "toGray8: unsupported ColorOrder"};
        }
        return {gray, {}};
    } catch (const cv::Exception& e) {
        return {{}, std::string("toGray8: ") + e.what()};
    }
}

DetectionResult detectCellsEx(const cv::Mat& image,
                              ColorOrder order,
                              const DetectionParams& params) {
    if (image.empty()) {
        return {{}, {}};  // 空图是合法输入：返回空结果
    }

    const GrayResult gray = toGray8(image, order);
    if (!gray) {
        return {{}, gray.error};
    }

    const MaskResult mask = makeBinaryMask(gray.image, params);
    if (!mask) {
        return {{}, mask.error};
    }

    std::vector<std::vector<cv::Point>> contours;
    try {
        cv::findContours(mask.mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    } catch (const cv::Exception& e) {
        return {{}, std::string("detectCellsEx: findContours failed: ") + e.what()};
    }

    std::vector<CellCandidate> cells;
    cells.reserve(contours.size());

    for (const auto& contour : contours) {
        const double area = cv::contourArea(contour);
        if (area < params.minArea || area > params.maxArea) {
            continue;
        }

        const cv::Moments moments = cv::moments(contour);
        if (moments.m00 <= 0.0) {
            continue;  // 算不出质心的退化轮廓
        }

        CellCandidate cell;
        cell.box = cv::boundingRect(contour);
        cell.area = area;
        cell.centroid = cv::Point2d(moments.m10 / moments.m00, moments.m01 / moments.m00);
        cells.push_back(cell);
    }

    // 稳定输出顺序：先按列（x）再按行（y），方便肉眼对照
    std::sort(cells.begin(), cells.end(), [](const CellCandidate& a, const CellCandidate& b) {
        if (a.box.x != b.box.x) {
            return a.box.x < b.box.x;
        }
        return a.box.y < b.box.y;
    });

    return {std::move(cells), {}};
}

std::vector<CellCandidate> detectCells(const cv::Mat& image, const DetectionParams& params) {
    if (image.empty()) {
        return {};
    }

    ColorOrder order = ColorOrder::BGR;
    if (image.channels() == 1) {
        order = ColorOrder::Gray;
    } else if (image.channels() == 4) {
        order = ColorOrder::BGRA;
    }
    // 2/5 通道等异常输入由 toGray8 返回错误，兼容入口只返回空
    return detectCellsEx(image, order, params).cells;
}

}  // namespace hemoview
