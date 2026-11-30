#pragma once

#include <QString>
#include <QImage>

namespace hemoview {
struct ImageLoadResult
{
    QImage image;
    QString error;
    bool ok() const { return !image.isNull(); }
};

ImageLoadResult loadImageFile(const QString& path);

}