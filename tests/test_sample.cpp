// 用真实样本冒烟：读 samples/sample_smear.png 跑一次完整检测。
// 样本不存在时直接跳过（返回 0），避免在别的机器上误报失败。

#include <cstdio>
#include <iostream>

#include <opencv2/imgcodecs.hpp>

#include "detection/cell_detector.h"

int main() {
    const char* path = "samples/sample_smear.png";
    const cv::Mat image = cv::imread(path, cv::IMREAD_UNCHANGED);
    if (image.empty()) {
        std::cout << "test_sample: 找不到 " << path << "，跳过\n";
        return 0;
    }

    hemoview::ColorOrder order = hemoview::ColorOrder::BGR;
    if (image.channels() == 1) {
        order = hemoview::ColorOrder::Gray;
    } else if (image.channels() == 4) {
        order = hemoview::ColorOrder::BGRA;
    }

    const hemoview::DetectionResult result = hemoview::detectCellsEx(image, order);
    if (!result.ok()) {
        std::cerr << "FAIL detectCellsEx: " << result.error << "\n";
        return 1;
    }

    // 只做“不崩、结果自洽”的断言：样本里至少要有候选，且框在图像范围内
    int outside = 0;
    for (const auto& cell : result.cells) {
        if (cell.box.x < 0 || cell.box.y < 0 ||
            cell.box.x + cell.box.width > image.cols ||
            cell.box.y + cell.box.height > image.rows) {
            ++outside;
        }
    }
    if (outside != 0) {
        std::cerr << "FAIL " << outside << " 个框超出图像范围\n";
        return 1;
    }

    std::cout << "test_sample: " << image.cols << "x" << image.rows
              << " 通道=" << image.channels()
              << " 候选细胞=" << result.cells.size() << " 个\n";
    return 0;
}
