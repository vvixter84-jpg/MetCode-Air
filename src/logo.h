#pragma once

#include <QPixmap>
#include <QString>

// Loads a transparent logo from resources, using the dark-glyph variant on
// light themes and a smooth high-DPI downscale for crisp rendering.
QPixmap logoPixmap(const QString &path, int size, bool dark);
