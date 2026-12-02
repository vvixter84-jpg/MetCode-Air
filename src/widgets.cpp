#include "widgets.h"

#include <QDate>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QTime>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace {

QToolButton *miniButton(const QString &text, const QString &tip)
{
    auto *button = new QToolButton;
    button->setObjectName("AirMini");
    button->setText(text);
    button->setToolTip(tip);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedSize(22, 22);
    return button;
}

QLabel *sectionTitle(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName("AirTitle");
    return label;
}

// Простая нарисованная погода: солнце и облако. Без сетевых запросов,
// чтобы виджет всегда работал мгновенно и не зависел от API.
class WeatherIcon : public QWidget {
public:
    explicit WeatherIcon(QWidget *parent = nullptr) : QWidget(parent)
    {
        setFixedSize(42, 42);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QColor sun("#a8ff62");
        painter.setPen(QPen(sun, 2.2, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(QColor(168, 255, 98, 35));
        painter.drawEllipse(QRectF(7, 7, 20, 20));
        for (int i = 0; i < 8; ++i) {
            const qreal angle = i * 3.14159265 / 4.0;
            const QPointF a(17 + std::cos(angle) * 13,
                            17 + std::sin(angle) * 13);
            const QPointF b(17 + std::cos(angle) * 17,
                            17 + std::sin(angle) * 17);
            painter.drawLine(a, b);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(235, 244, 237, 220));
        painter.drawRoundedRect(QRectF(18, 24, 19, 9), 4, 4);
        painter.drawEllipse(QRectF(21, 20, 9, 9));
        painter.drawEllipse(QRectF(27, 22, 7, 7));
    }
};

} // namespace

// ---------------------------------------------------------------------------
// Timers
// ---------------------------------------------------------------------------

TimersWidget::TimersWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("AirCard");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(5);

    auto *header = new QHBoxLayout;
    header->addWidget(sectionTitle("Таймеры"));
    header->addStretch();
    auto *add = miniButton("＋", "Добавить таймер");
    connect(add, &QToolButton::clicked, this, [this] {
        bool ok = false;
        const int minutes = QInputDialog::getInt(
            this, "Новый таймер", "Минут:", 10, 1, 180, 1, &ok);
        if (ok) {
            addTimer(QString("Focus %1").arg(timers_.size() + 1), minutes * 60);
        }
    });
    header->addWidget(add);
    layout->addLayout(header);

    listLayout_ = new QVBoxLayout;
    listLayout_->setSpacing(3);
    layout->addLayout(listLayout_);

    // Стартовый набор: Pomodoro и короткий перерыв.
    addTimer("Pomodoro", 25 * 60);
    addTimer("Перерыв", 5 * 60);

    ticker_.setInterval(1000);
    connect(&ticker_, &QTimer::timeout, this, &TimersWidget::tick);
    ticker_.start();
}

QString TimersWidget::formatTime(int seconds)
{
    return QString("%1:%2")
        .arg(seconds / 60, 2, 10, QChar('0'))
        .arg(seconds % 60, 2, 10, QChar('0'));
}

void TimersWidget::addTimer(const QString &name, int seconds)
{
    auto *item = new TimerItem;
    item->name = name;
    item->total = std::max(1, seconds);
    item->remaining = item->total;

    auto *row = new QWidget;
    auto *rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 1, 0, 1);
    rowLayout->setSpacing(4);
    auto *nameLabel = new QLabel(name);
    nameLabel->setObjectName("AirMuted");
    rowLayout->addWidget(nameLabel, 1);

    auto *clock = new QLabel(formatTime(item->remaining));
    clock->setObjectName("TimerTime");
    clock->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock->setMinimumWidth(54);
    rowLayout->addWidget(clock);

    auto *toggle = miniButton("▶", "Старт/пауза");
    auto *reset = miniButton("↺", "Сбросить");
    auto *remove = miniButton("×", "Удалить");
    rowLayout->addWidget(toggle);
    rowLayout->addWidget(reset);
    rowLayout->addWidget(remove);

    item->clock = clock;
    item->toggle = toggle;
    item->row = row;
    timers_.append(item);
    listLayout_->addWidget(row);

    connect(toggle, &QToolButton::clicked, this,
            [this, item] { toggleTimer(item); });
    connect(reset, &QToolButton::clicked, this,
            [this, item] { resetTimer(item); });
    connect(remove, &QToolButton::clicked, this,
            [this, item] { removeTimer(item); });
}

void TimersWidget::removeTimer(TimerItem *item)
{
    timers_.removeAll(item);
    listLayout_->removeWidget(item->row);
    item->row->deleteLater();
    delete item;
}

void TimersWidget::toggleTimer(TimerItem *item)
{
    item->running = !item->running;
    item->toggle->setText(item->running ? "Ⅱ" : "▶");
}

void TimersWidget::resetTimer(TimerItem *item)
{
    item->remaining = item->total;
    item->running = false;
    item->toggle->setText("▶");
    item->clock->setText(formatTime(item->remaining));
}

void TimersWidget::tick()
{
    for (TimerItem *item : timers_) {
        if (!item->running) {
            continue;
        }
        if (item->remaining > 0) {
            --item->remaining;
            item->clock->setText(formatTime(item->remaining));
        }
        if (item->remaining == 0) {
            item->running = false;
            item->toggle->setText("▶");
        }
    }
}

// ---------------------------------------------------------------------------
// Время и погода
// ---------------------------------------------------------------------------

TimeWeatherWidget::TimeWeatherWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("AirCard");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(4);

    auto *header = new QHBoxLayout;
    header->addWidget(sectionTitle("Время и погода"));
    header->addStretch();
    layout->addLayout(header);

    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    auto *clockBox = new QVBoxLayout;
    clockBox->setSpacing(0);
    timeLabel_ = new QLabel("--:--");
    timeLabel_->setObjectName("AirTime");
    dateLabel_ = new QLabel;
    dateLabel_->setObjectName("AirMuted");
    clockBox->addWidget(timeLabel_);
    clockBox->addWidget(dateLabel_);
    row->addLayout(clockBox, 1);
    row->addWidget(new WeatherIcon);
    layout->addLayout(row);

    weatherLabel_ = new QLabel("Ясно  ·  +18°");
    weatherLabel_->setObjectName("AirMuted");
    layout->addWidget(weatherLabel_);

    timer_.setInterval(1000);
    connect(&timer_, &QTimer::timeout, this, &TimeWeatherWidget::refresh);
    timer_.start();
    refresh();
}

void TimeWeatherWidget::refresh()
{
    const QTime now = QTime::currentTime();
    timeLabel_->setText(now.toString("HH:mm"));
    const QLocale russian(QLocale::Russian);
    dateLabel_->setText(russian.toString(QDate::currentDate(), "dddd, d MMMM"));
}

// ---------------------------------------------------------------------------
// Ascii-питомец
// ---------------------------------------------------------------------------

AsciiPetWidget::AsciiPetWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("AirCard");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(4);

    auto *header = new QHBoxLayout;
    header->addWidget(sectionTitle("Ascii питомец"));
    header->addStretch();
    auto *petButton = miniButton("♥", "Погладить котика");
    header->addWidget(petButton);
    layout->addLayout(header);

    petLabel_ = new QLabel;
    petLabel_->setObjectName("PetAscii");
    petLabel_->setAlignment(Qt::AlignCenter);
    petLabel_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    // Левый отступ сдвигает весь блок котика вправо от центра карточки.
    petLabel_->setContentsMargins(24, 0, 0, 0);
    petLabel_->setMinimumHeight(58);
    layout->addWidget(petLabel_);

    stateLabel_ = new QLabel("кот проснулся");
    stateLabel_->setObjectName("AirMuted");
    stateLabel_->setAlignment(Qt::AlignCenter);
    layout->addWidget(stateLabel_);

    connect(petButton, &QToolButton::clicked, this, &AsciiPetWidget::pet);
    lastActivity_.start();

    timer_.setInterval(1000);
    connect(&timer_, &QTimer::timeout, this, &AsciiPetWidget::refresh);
    timer_.start();
    refresh();
}

void AsciiPetWidget::notifyActivity()
{
    lastActivity_.restart();
    if (sleeping_) {
        sleeping_ = false;
        stateLabel_->setText("кот проснулся");
        refresh();
    }
}

void AsciiPetWidget::pet()
{
    notifyActivity();
    ++hearts_;
    stateLabel_->setText(QString("мур-мур  ♥ %1").arg(hearts_));
    refresh();
}

void AsciiPetWidget::refresh()
{
    const qint64 idle = lastActivity_.elapsed() / 1000;
    if (idle > 20 && !sleeping_) {
        sleeping_ = true;
        stateLabel_->setText("кот уснул — подвигай мышкой");
    }
    if (sleeping_) {
        petLabel_->setText("  /\\_/\\  \n ( -.- ) \n  > ^ <  \n   zZz   ");
    } else {
        petLabel_->setText("  /\\_/\\  \n ( o.o ) \n  > ^ <  ");
    }
}
