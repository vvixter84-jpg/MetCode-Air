#pragma once

#include <QColor>
#include <QTimer>
#include <QVector>
#include <QWidget>

// Полупрозрачный слой со снегом для новогодней темы.
// Слой не принимает мышь, поэтому не мешает работе с редактором.
class SnowOverlay : public QWidget {
public:
    explicit SnowOverlay(QWidget *parent = nullptr);

    void setActive(bool active);
    bool isActive() const { return active_; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Flake {
        qreal x = 0;
        qreal y = 0;
        qreal vy = 0;
        qreal drift = 0;
        qreal size = 1;
        qreal phase = 0;
        QColor color;
    };

    void rebuild();
    void resetFlake(Flake &flake, bool aboveTop);
    void tick();

    QTimer timer_;
    QVector<Flake> flakes_;
    qreal time_ = 0;
    bool active_ = false;
};
