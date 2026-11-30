// 解码层测试：写一张 BMP 再读回来；不存在的文件要返回错误而不是崩。

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QImageWriter>
#include <iostream>

#include "imaging/image_loader.h"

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
    QCoreApplication app(argc, argv);  // 图片插件（BMP/PNG）需要 QCoreApplication
    QImage source(64, 48, QImage::Format_RGB32);
    source.fill(Qt::red);
    const QString path = QDir::current().filePath("hemoview_loader_test.bmp");
    {
        QImageWriter writer(path, "bmp");
        const bool ok = writer.write(source);
        if (!ok) std::cerr << "writer error: " << writer.errorString().toStdString() << "\n";
        CHECK(ok);
    }

    const auto loaded = hemoview::loadImageFile(path);
    CHECK(loaded.ok());
    CHECK(loaded.image.width() == 64);
    CHECK(loaded.image.height() == 48);
    QFile::remove(path);

    const auto missing = hemoview::loadImageFile("definitely_missing_12345.png");
    CHECK(!missing.ok());
    CHECK(!missing.error.isEmpty());

    if (g_failures != 0) {
        std::cerr << g_failures << " 处断言失败\n";
        return 1;
    }
    std::cout << "test_image_loader: 全部通过\n";
    return 0;
}
