#include "splash.h"

#include <QApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QWindow>

namespace {
qreal easeOut(qreal t)
{
    t = qBound(0.0, t, 1.0);
    return 1.0 - (1.0 - t) * (1.0 - t);
}
}

Splash::Splash(QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
    , logo_(":/assets/app-mark.png")
{
    setObjectName("Splash");
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setFocusPolicy(Qt::StrongFocus);
    setWindowTitle("MetCode");
    setWindowIcon(QIcon(":/assets/app-logo.png"));
    setFixedSize(1120, 720);
    centerOnScreen();

    connect(&timer_, &QTimer::timeout, this, [this] {
        update();
        if (elapsed_.elapsed() >= 3250) {
            finish();
        }
    });
    elapsed_.start();
    timer_.start(16);
}

void Splash::centerOnScreen()
{
    if (const QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        move(available.center() - rect().center());
    }
}

void Splash::finish()
{
    if (finished_) {
        return;
    }
    finished_ = true;
    timer_.stop();
    emit finished();
}

void Splash::mousePressEvent(QMouseEvent *event)
{
    Q_UNUSED(event)
    finish();
}

void Splash::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Space
        || event->key() == Qt::Key_Return) {
        finish();
        return;
    }
    QWidget::keyPressEvent(event);
}

void Splash::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal t = qBound<qreal>(0.0, elapsed_.elapsed() / 3250.0, 1.0);
    const qreal fade = t > 0.90 ? qMax<qreal>(0.0, (1.0 - t) / 0.10) : 1.0;
    p.setOpacity(fade);

    // Deep black base.
    p.fillRect(rect(), QColor("#040705"));

    // Green ambient glow from the lower-right corner.
    QRadialGradient glow(QPointF(width() * 0.86, height() * 0.92),
                         width() * 0.92);
    glow.setColorAt(0.0, QColor(40, 240, 120, 108));
    glow.setColorAt(0.22, QColor(23, 130, 70, 66));
    glow.setColorAt(0.62, QColor(6, 35, 20, 34));
    glow.setColorAt(1.0, QColor(4, 7, 5, 0));
    p.fillRect(rect(), glow);

    // Logo.
    const qreal appear = easeOut(t / 0.32);
    const int logoSize = 168;
    p.setOpacity(fade * qMin<qreal>(1.0, appear * 1.4));
    const QRectF logoRect(width() / 2.0 - logoSize / 2.0,
                          height() / 2.0 - 190, logoSize, logoSize);
    p.drawPixmap(logoRect.toRect(), logo_);

    // Wordmark.
    p.setOpacity(fade * qBound<qreal>(0.0, (t - 0.22) / 0.24, 1.0));
    QFont brand("Segoe UI", 24, QFont::DemiBold);
    brand.setLetterSpacing(QFont::AbsoluteSpacing, 0.4);
    p.setFont(brand);
    p.setPen(QColor("#f2fff5"));
    p.drawText(QRect(0, int(logoRect.bottom()) + 18, width(), 44),
               Qt::AlignHCenter | Qt::AlignTop, "MetCode Air");

    // Tagline with a thin outline, like the concept.
    p.setOpacity(fade * qBound<qreal>(0.0, (t - 0.40) / 0.28, 1.0));
    QFont tagline("Segoe UI", 34, QFont::Light);
    tagline.setLetterSpacing(QFont::AbsoluteSpacing, 3.0);
    QPainterPath textPath;
    const QString tag = "code. easy.";
    const QFontMetricsF fm(tagline);
    const qreal textWidth = fm.horizontalAdvance(tag);
    textPath.addText((width() - textWidth) / 2.0,
                     logoRect.bottom() + 108, tagline, tag);
    QPen outline(QColor(210, 255, 222, 205));
    outline.setWidthF(1.25);
    p.setPen(outline);
    p.setBrush(Qt::NoBrush);
    p.drawPath(textPath);

    // Progress.
    const int barW = 260;
    const int barX = (width() - barW) / 2;
    const int barY = height() - 72;
    QPainterPath track;
    track.addRoundedRect(QRectF(barX, barY, barW, 3), 1.5, 1.5);
    p.fillPath(track, QColor(255, 255, 255, 18));
    QPainterPath fill;
    fill.addRoundedRect(QRectF(barX, barY, barW * t, 3), 1.5, 1.5);
    p.fillPath(fill, QColor("#38e27a"));

    p.setOpacity(fade * 0.72);
    QFont hint("Segoe UI", 8);
    p.setFont(hint);
    p.setPen(QColor("#6f907a"));
    p.drawText(QRect(0, barY + 14, width(), 22),
               Qt::AlignHCenter, "METEOR  ·  METSCRIPT  ·  v3");

    // Skip hint.
    p.setOpacity(fade * 0.40);
    p.setPen(QColor("#55705e"));
    p.drawText(QRect(0, height() - 36, width() - 24, 20),
               Qt::AlignRight, "нажми, чтобы пропустить");
}
