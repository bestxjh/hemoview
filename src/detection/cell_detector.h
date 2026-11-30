#pragma once

#include <string>
#include <vector>

#include <opencv2/core.hpp>

namespace hemoview{

struct CellCandidate {
    cv::Rect box;                          ///  外接矩形
    cv::Point2d centroid;                  ///   质心
    double area = 0.0;                     ///    轮廓面积
};

struct DetectionParams {
    int minArea = 50;                      ///< 小于这个面积的噪点丢掉
    int maxArea = 5000;                    ///< 大于这个面积的（背景/成片）丢掉
    int blurKernel = 5;                    ///< 高斯模糊核（奇数；偶数会自动 +1）
};

enum class ColorOrder {
    Gray,
    BGR,
    RGB,
    BGRA,
    RGBA,
};

struct GrayResult {
    cv::Mat image;
    std::string error;
    explicit operator bool() const noexcept { return !image.empty(); }
};

struct DetectionResult
{
    std::vector<CellCandidate> cells;
    std::string error;
    bool ok() const noexcept { return error.empty(); } 
};


/// 转 8 位灰度（不修改入参）。
///
/// 契约：
///   - 只接受 CV_8U；16U/32F 请先按业务做窗宽窗位再传；
///   - order 必须与真实通道一致，否则返回错误；
///   - 4 通道忽略 alpha，调用方负责透明背景合成；
///   - 失败返回 error，不抛异常到调用方。
GrayResult toGray8(const cv::Mat& image, ColorOrder order);

/// 生产入口：显式颜色顺序，错误通过 DetectionResult::error 返回。
DetectionResult detectCellsEx(const cv::Mat& image,
                              ColorOrder order,
                              const DetectionParams& params = {});


/// 兼容入口：按通道数猜 Gray/BGR/BGRA，失败返回空。
/// 新代码请用 detectCellsEx()，不要依赖这里的猜测。
std::vector<CellCandidate> detectCells(const cv::Mat& image,
                                       const DetectionParams& params = {});


} //namespace