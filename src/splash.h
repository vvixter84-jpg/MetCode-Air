#pragma once

#include <QElapsedTimer>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

class Splash : public QWidget {
    Q_OBJECT
public:
    explicit Splash(QWidget *parent = nullptr);

signals:
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void finish();
    void centerOnScreen();

    QElapsedTimer elapsed_;
    QTimer timer_;
    QPixmap logo_;
    bool finished_ = false;
};
