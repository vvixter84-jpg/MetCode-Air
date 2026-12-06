#pragma once

#include <QColor>
#include <QList>
#include <QString>

struct Theme {
    QString id;
    QString name;
    bool dark = true;
    bool live = false;       // сезонная/анимированная тема с пометкой LIVE

    QColor bg;
    QColor panel;
    QColor surface;
    QColor surfaceAlt;
    QColor hover;
    QColor border;
    QColor text;
    QColor muted;
    QColor dim;
    QColor accent;
    QColor accentHover;
    QColor accentLight;
    QColor accentDark;
    QColor accentAlt;        // второй акцент: красный для New Year
    QColor onAccent;
    QColor selection;
    QColor editor;
    QColor gutter;
    QColor canvas;
    QColor grid;
    QColor success;
    QColor warning;
    QColor error;

    QColor synDirective;
    QColor synComment;
    QColor synKeyword;
    QColor synBuiltin;
    QColor synString;
    QColor synVariable;
    QColor synNumber;
    QColor synOperator;
    QColor synMove;
    QColor synBracket;
};

namespace Themes {
QList<Theme> all();
QString styleSheet(const Theme &theme);
Theme makeDark(const QString &id, const QString &name,
               const QString &bg, const QString &panel,
               const QString &surface, const QString &text,
               const QString &muted, const QString &accent,
               const QString &accentSoft, const QString &stringColor);
Theme makePaper();
QColor mix(const QColor &a, const QColor &b, qreal t);
} // namespace Themes
