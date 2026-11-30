// 检测模块的测试（不需要真实血涂片，全部用合成图）。

#include <cmath>
#include <iostream>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "detection/cell_detector.h"

namespace {

int g_failures = 0;

#define CHECK(cond)                                                                        \
    do {                                                                                   \
        if (!(cond)) {                                                                     \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n";        \
            ++g_failures;                                                                  \
        }                                                                                  \
    } while (0)

#define CHECK_COUNT(actual, expected, label)                                               \
    do {                                                                                   \
        const auto _n = (actual);                                                          \
        if (_n != static_cast<std::size_t>(expected)) {                                    \
            std::cerr << "FAIL " << label << ": 期望 " << (expected) << " 个，实际 " << _n  \
                      << " 个\n";                                                          \
            ++g_failures;                                                                  \
        }                                                                                  \
    } while (0)

cv::Mat lightCanvas(int width = 300, int height = 200) {
    return cv::Mat(height, width, CV_8UC1, cv::Scalar(240));
}

void drawCell(cv::Mat& image, cv::Point center, int radius, int value = 40) {
    cv::circle(image, center, radius, cv::Scalar(value), cv::FILLED);
}

}  // namespace

int main() {
    using namespace hemoview;

    // 1) 空图：不崩，返回空
    {
        const auto cells = detectCells(cv::Mat());
        CHECK_COUNT(cells.size(), 0, "空图");
    }

    // 2) 纯背景：没有细胞，不能把整张图当成一个目标
    {
        const auto cells = detectCells(lightCanvas());
        CHECK_COUNT(cells.size(), 0, "纯背景");
    }

    // 3) 一个细胞：数量、外接框、质心、面积
    {
        auto image = lightCanvas();
        drawCell(image, {80, 100}, 12);
        const auto cells = detectCells(image);
        CHECK_COUNT(cells.size(), 1, "单个细胞");
        if (cells.size() == 1) {
            CHECK(cells[0].box.contains(cv::Point(80, 100)));
            CHECK(cells[0].area > 250.0 && cells[0].area < 700.0);
            CHECK(std::abs(cells[0].centroid.x - 80.0) < 3.0);
            CHECK(std::abs(cells[0].centroid.y - 100.0) < 3.0);
        }
    }

    // 4) 两个细胞：按 x 排序，框分别罩住两个中心
    {
        auto image = lightCanvas();
        drawCell(image, {60, 100}, 10);
        drawCell(image, {180, 100}, 10);
        const auto cells = detectCells(image);
        CHECK_COUNT(cells.size(), 2, "两个细胞");
        if (cells.size() == 2) {
            CHECK(cells[0].box.x < cells[1].box.x);
            CHECK(cells[0].box.contains(cv::Point(60, 100)));
            CHECK(cells[1].box.contains(cv::Point(180, 100)));
        }
    }

    // 5) 噪点：小于 minArea 的点要被过滤
    {
        auto image = lightCanvas();
        drawCell(image, {40, 40}, 1);
        drawCell(image, {120, 40}, 1);
        drawCell(image, {200, 40}, 1);
        const auto cells = detectCells(image);
        CHECK_COUNT(cells.size(), 0, "小噪点");
    }

    // 6) 大片背景：大于 maxArea 的要被过滤
    {
        auto image = lightCanvas();
        drawCell(image, {150, 100}, 60);
        const auto cells = detectCells(image);
        CHECK_COUNT(cells.size(), 0, "超大色块");
    }

    // 7) 彩色图（BGR）：也应该能检测
    {
        cv::Mat image(200, 300, CV_8UC3, cv::Scalar(240, 240, 240));
        cv::circle(image, {100, 100}, 12, cv::Scalar(40, 40, 40), cv::FILLED);
        const auto cells = detectCells(image);
        CHECK_COUNT(cells.size(), 1, "彩色图");
    }

    // 8) 稳定性：同一张图两次调用，结果数量/质心一致
    {
        auto image = lightCanvas();
        drawCell(image, {80, 100}, 12);
        const auto first = detectCells(image);
        const auto second = detectCells(image);
        CHECK_COUNT(second.size(), first.size(), "重复调用数量");
        if (first.size() == second.size() && !first.empty()) {
            CHECK(std::abs(first[0].centroid.x - second[0].centroid.x) < 0.001);
            CHECK(std::abs(first[0].centroid.y - second[0].centroid.y) < 0.001);
        }
    }

    if (g_failures != 0) {
        std::cerr << "\n" << g_failures << " 处失败\n";
        return 1;
    }
    std::cout << "test_cell_detector: 全绿，检测模块可以接 UI 了\n";
    return 0;
}
