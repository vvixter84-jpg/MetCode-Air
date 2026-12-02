#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QTimer>
#include <QWidget>

class QLabel;
class QVBoxLayout;
class QToolButton;

// Небольшие виджеты правой панели MetCode Air.
// Все таймеры обновляются одним QTimer раз в секунду, чтобы интерфейс
// не создавал лишнюю нагрузку.

class TimersWidget : public QWidget {
    Q_OBJECT
public:
    explicit TimersWidget(QWidget *parent = nullptr);

private:
    struct TimerItem {
        QString name;
        int total = 0;
        int remaining = 0;
        bool running = false;
        QLabel *clock = nullptr;
        QToolButton *toggle = nullptr;
        QWidget *row = nullptr;
    };

    void addTimer(const QString &name, int seconds);
    void removeTimer(TimerItem *item);
    void toggleTimer(TimerItem *item);
    void resetTimer(TimerItem *item);
    void tick();
    static QString formatTime(int seconds);

    QVBoxLayout *listLayout_ = nullptr;
    QList<TimerItem *> timers_;
    QTimer ticker_;
};

class TimeWeatherWidget : public QWidget {
    Q_OBJECT
public:
    explicit TimeWeatherWidget(QWidget *parent = nullptr);

private:
    void refresh();

    QLabel *timeLabel_ = nullptr;
    QLabel *dateLabel_ = nullptr;
    QLabel *weatherLabel_ = nullptr;
    QTimer timer_;
};

class AsciiPetWidget : public QWidget {
    Q_OBJECT
public:
    explicit AsciiPetWidget(QWidget *parent = nullptr);

    // Любое действие пользователя будит питомца.
    void notifyActivity();

private:
    void refresh();
    void pet();

    QLabel *petLabel_ = nullptr;
    QLabel *stateLabel_ = nullptr;
    QElapsedTimer lastActivity_;
    QTimer timer_;
    int hearts_ = 0;
    bool sleeping_ = false;
};
