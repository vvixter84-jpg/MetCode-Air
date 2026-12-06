#include "snowoverlay.h"

#include <QPainter>
#include <QRandomGenerator>
#include <QResizeEvent>

#include <algorithm>
#include <cmath>

SnowOverlay::SnowOverlay(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("SnowOverlay");
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setFocusPolicy(Qt::NoFocus);
    setVisible(false);

    timer_.setInterval(33); // примерно 30 кадров в секунду
    connect(&timer_, &QTimer::timeout, this, &SnowOverlay::tick);
}

void SnowOverlay::setActive(bool active)
{
    if (active_ == active) {
        return;
    }
    active_ = active;
    if (active_) {
        if (flakes_.isEmpty()) {
            rebuild();
        }
        setGeometry(parentWidget() ? parentWidget()->rect() : rect());
        raise();
        show();
        timer_.start();
    } else {
        timer_.stop();
        hide();
    }
}

void SnowOverlay::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (active_) {
        rebuild();
    }
}

void SnowOverlay::rebuild()
{
    flakes_.clear();
    if (width() <= 0 || height() <= 0) {
        return;
    }

    // Количество снежинок зависит от площади окна, но ограничено,
    // чтобы анимация не нагружала процессор на 4K-мониторах.
    const int count = std::clamp(width() * height() / 18000, 55, 150);
    flakes_.reserve(count);

    auto *rng = QRandomGenerator::global();
    for (int i = 0; i < count; ++i) {
        Flake flake;
        resetFlake(flake, false);
        flake.y = rng->bounded(qMax(1, height() + 20));
        flakes_.append(flake);
    }
}

void SnowOverlay::resetFlake(Flake &flake, bool aboveTop)
{
    auto *rng = QRandomGenerator::global();
    flake.x = rng->bounded(qMax(1, width()));
    flake.y = aboveTop ? -rng->bounded(20, 100)
                       : rng->bounded(qMax(1, height()));
    flake.vy = 18.0 + rng->bounded(52.0);
    flake.drift = (rng->bounded(2.0) - 1.0) * 14.0;
    flake.size = 0.9 + rng->bounded(2.1);
    flake.phase = rng->bounded(6.283185307);

    // В основном снег белый, но редкие зелёные и красные искры
    // поддерживают красно-зелёную палитру темы.
    const int colorRoll = rng->bounded(100);
    if (colorRoll < 9) {
        flake.color = QColor(150, 255, 188, 145);
    } else if (colorRoll < 17) {
        flake.color = QColor(255, 142, 151, 130);
    } else {
        flake.color = QColor(238, 255, 246, 110 + rng->bounded(75));
    }
}

void SnowOverlay::tick()
{
    constexpr qreal dt = 0.033;
    time_ += dt;
    for (Flake &flake : flakes_) {
        flake.y += flake.vy * dt;
        flake.x += (flake.drift + std::sin(time_ * 1.8 + flake.phase) * 5.0) * dt;
        if (flake.y > height() + 8
            || flake.x < -20 || flake.x > width() + 20) {
            resetFlake(flake, true);
        }
    }
    update();
}

void SnowOverlay::paintEvent(QPaintEvent *)
{
    if (!active_ || flakes_.isEmpty()) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    for (const Flake &flake : flakes_) {
        painter.setBrush(flake.color);
        painter.drawEllipse(QRectF(flake.x, flake.y, flake.size, flake.size));
    }
}
