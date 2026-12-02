#include "logo.h"

#include <QApplication>
#include <QFile>

QPixmap logoPixmap(const QString &path, int size, bool dark)
{
    QString actual = path;
    if (!dark) {
        QString light = path;
        light.replace(".png", "-light.png");
        if (QFile::exists(light)) {
            actual = light;
        }
    }
    QPixmap source(actual);
    if (source.isNull()) {
        return {};
    }
    const qreal ratio = qApp ? qApp->devicePixelRatio() : 1.0;
    const int pixels = qMax(1, qRound(size * ratio));
    QPixmap scaled = source.scaled(pixels, pixels, Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(ratio);
    return scaled;
}
