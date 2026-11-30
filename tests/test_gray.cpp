// 灰度入口的契约测试：通道/位深/颜色顺序/失败路径。

#include <cmath>
#include <iostream>

#include <opencv2/core.hpp>

#include "detection/cell_detector.h"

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

int main() {
    using namespace hemoview;

    // 1) 8UC1：原样返回
    {
        const cv::Mat gray(10, 10, CV_8UC1, cv::Scalar(128));
        const auto result = toGray8(gray, ColorOrder::Gray);
        CHECK(result);
        CHECK(result.image.type() == CV_8UC1);
    }

    // 2) 同一份字节按 BGR / RGB 解释，灰度值应明显不同
    {
        const cv::Mat bgr(10, 10, CV_8UC3, cv::Scalar(255, 0, 0));
        const auto asBgr = toGray8(bgr, ColorOrder::BGR);
        const auto asRgb = toGray8(bgr, ColorOrder::RGB);
        CHECK(asBgr);
        CHECK(asRgb);
        const int diff = std::abs(static_cast<int>(asBgr.image.at<uchar>(0, 0)) -
                                  static_cast<int>(asRgb.image.at<uchar>(0, 0)));
        CHECK(diff > 30);
    }

    // 3) 4 通道 BGRA：能转（当前策略是忽略 alpha）
    {
        const cv::Mat bgra(10, 10, CV_8UC4, cv::Scalar(255, 0, 0, 255));
        const auto result = toGray8(bgra, ColorOrder::BGRA);
        CHECK(result);
        CHECK(result.image.type() == CV_8UC1);
    }

    // 4) 16 位：入口明确拒绝，而不是悄悄截断
    {
        const cv::Mat gray16(10, 10, CV_16UC1, cv::Scalar(1000));
        const auto result = toGray8(gray16, ColorOrder::Gray);
        CHECK(!result);
        CHECK(!result.error.empty());
    }

    // 5) 2 通道：不支持的通道数要报错
    {
        const cv::Mat two(10, 10, CV_8UC2, cv::Scalar(1, 2));
        const auto result = toGray8(two, ColorOrder::Gray);
        CHECK(!result);
        CHECK(!result.error.empty());
    }

    // 6) 空图：报错，不静默通过
    {
        const auto result = toGray8(cv::Mat(), ColorOrder::Gray);
        CHECK(!result);
        CHECK(!result.error.empty());
    }

    // 7) detectCellsEx：16 位图返回错误，而不是空结果
    {
        const cv::Mat gray16(20, 20, CV_16UC1, cv::Scalar(1000));
        const auto result = detectCellsEx(gray16, ColorOrder::Gray);
        CHECK(!result.ok());
        CHECK(!result.error.empty());
    }

    // 8) detectCellsEx：空图是合法输入，返回空结果且无错误
    {
        const auto result = detectCellsEx(cv::Mat(), ColorOrder::BGR);
        CHECK(result.ok());
        CHECK(result.cells.empty());
    }

    if (g_failures != 0) {
        std::cerr << "\n" << g_failures << " 处失败\n";
        return 1;
    }
    std::cout << "test_gray: 全部通过\n";
    return 0;
}
