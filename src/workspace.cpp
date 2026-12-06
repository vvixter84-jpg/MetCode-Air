#include "workspace.h"

#include "codeeditor.h"
#include "logo.h"
#include "meteorrunner.h"
#include "snowoverlay.h"
#include "welcome.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QEnterEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QToolButton>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>
#include <QVector>
#include <QWheelEvent>

#include "widgets.h"

#include <algorithm>

namespace {

QString monoFamily()
{
    const QStringList families = QFontDatabase::families();
    for (const QString &name : {"Cascadia Code", "Cascadia Mono",
                                "JetBrains Mono", "Fira Code",
                                "Consolas"}) {
        if (families.contains(name)) {
            return name;
        }
    }
    return "Consolas";
}

QLabel *makeLabel(const QString &text, const char *name = nullptr)
{
    auto *l = new QLabel(text);
    if (name) {
        l->setObjectName(name);
    }
    return l;
}

QFrame *hairline()
{
    auto *line = new QFrame;
    line->setObjectName("Hairline");
    line->setFixedHeight(1);
    return line;
}

class ActivityButton : public QToolButton {
public:
    enum class Kind { Explorer, Search, Source, Run, Extensions,
                      Libraries, GitHub, Settings, Account };

    ActivityButton(Kind kind, const QString &tooltip, QWidget *parent = nullptr)
        : QToolButton(parent), kind_(kind)
    {
        setObjectName("Activity");
        setToolTip(tooltip);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(38, 38);
        setAttribute(Qt::WA_Hover, true);
    }

    void setActive(bool active)
    {
        if (active_ != active) {
            active_ = active;
            update();
        }
    }

    void setColors(const QColor &normal, const QColor &accent,
                   const QColor &hover)
    {
        normal_ = normal;
        accent_ = accent;
        hover_ = hover;
        update();
    }

protected:
    void enterEvent(QEnterEvent *event) override
    {
        QToolButton::enterEvent(event);
        update();
    }

    void leaveEvent(QEvent *event) override
    {
        QToolButton::leaveEvent(event);
        update();
    }

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        if (underMouse()) {
            p.fillRect(rect(), hover_);
        }
        if (active_) {
            QColor tint = accent_;
            tint.setAlpha(24);
            p.fillRect(rect(), tint);
            p.fillRect(QRect(0, 8, 2, height() - 16), accent_);
        }
        const QColor color = active_ ? accent_ : normal_;
        QPen pen(color, 1.4);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0 - 1;

        switch (kind_) {
        case Kind::Explorer:
            p.drawRoundedRect(QRectF(cx - 7, cy - 8, 9, 13), 1.5, 1.5);
            p.drawRoundedRect(QRectF(cx - 2, cy - 4, 9, 13), 1.5, 1.5);
            break;
        case Kind::Search:
            p.drawEllipse(QRectF(cx - 8, cy - 8, 11, 11));
            p.drawLine(QPointF(cx + 2, cy + 2), QPointF(cx + 8, cy + 8));
            break;
        case Kind::Source:
            p.drawEllipse(QRectF(cx - 8, cy - 9, 4.5, 4.5));
            p.drawEllipse(QRectF(cx - 8, cy + 4, 4.5, 4.5));
            p.drawEllipse(QRectF(cx + 3, cy - 2, 4.5, 4.5));
            p.drawLine(QPointF(cx - 5.7, cy - 4.5),
                       QPointF(cx - 5.7, cy + 5));
            p.drawLine(QPointF(cx - 4, cy - 2),
                       QPointF(cx + 4, cy + 1.5));
            break;
        case Kind::Run: {
            QPolygonF triangle;
            triangle << QPointF(cx - 5, cy - 7)
                     << QPointF(cx + 7, cy)
                     << QPointF(cx - 5, cy + 7);
            p.drawPolygon(triangle);
            break;
        }
        case Kind::Extensions:
            p.drawRoundedRect(QRectF(cx - 8, cy - 8, 6, 6), 1, 1);
            p.drawRoundedRect(QRectF(cx + 2, cy - 8, 6, 6), 1, 1);
            p.drawRoundedRect(QRectF(cx - 8, cy + 2, 6, 6), 1, 1);
            p.drawRoundedRect(QRectF(cx + 2, cy + 2, 6, 6), 1, 1);
            break;
        case Kind::Libraries:
            // Полка с книгами и заметный замок справа.
            p.drawLine(QPointF(cx - 9, cy + 8), QPointF(cx + 9, cy + 8));
            p.drawRoundedRect(QRectF(cx - 9, cy - 8, 4, 13), 1, 1);
            p.drawRoundedRect(QRectF(cx - 4, cy - 10, 4, 15), 1, 1);
            p.drawRoundedRect(QRectF(cx + 1, cy - 7, 5, 12), 1, 1);
            p.drawArc(QRectF(cx + 2, cy - 3, 9, 8), 0, 180 * 16);
            p.drawRoundedRect(QRectF(cx + 1, cy + 1, 11, 8), 2, 2);
            p.setBrush(color);
            p.drawEllipse(QRectF(cx + 5, cy + 4, 3, 3));
            p.setBrush(Qt::NoBrush);
            break;
        case Kind::GitHub:
            // Узнаваемый силуэт кота GitHub в минималистичной форме.
            p.drawEllipse(QRectF(cx - 7, cy - 7, 14, 12));
            p.drawLine(QPointF(cx - 6, cy - 6), QPointF(cx - 3, cy - 10));
            p.drawLine(QPointF(cx + 6, cy - 6), QPointF(cx + 3, cy - 10));
            p.setBrush(color);
            p.drawEllipse(QRectF(cx - 4, cy - 4, 1.6, 1.6));
            p.drawEllipse(QRectF(cx + 2.4, cy - 4, 1.6, 1.6));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(cx - 3, cy + 1, 6, 4), 200 * 16, 140 * 16);
            break;
        case Kind::Settings:
            p.drawLine(QPointF(cx - 8, cy - 5), QPointF(cx + 8, cy - 5));
            p.drawLine(QPointF(cx - 8, cy + 5), QPointF(cx + 8, cy + 5));
            p.drawEllipse(QRectF(cx - 5, cy - 7, 4, 4));
            p.drawEllipse(QRectF(cx + 1, cy + 3, 4, 4));
            break;
        case Kind::Account:
            p.drawEllipse(QRectF(cx - 4, cy - 8, 8, 8));
            p.drawArc(QRectF(cx - 8, cy + 1, 16, 12), 0, 180 * 16);
            break;
        }
    }

private:
    Kind kind_;
    bool active_ = false;
    QColor normal_ = QColor("#9a9a9a");
    QColor accent_ = QColor("#ffffff");
    QColor hover_ = QColor("#202020");
};

ActivityButton *activityButton(ActivityButton::Kind kind, const QString &tip,
                               QWidget *parent, QWidget *bar)
{
    auto *button = new ActivityButton(kind, tip, parent);
    bar->layout()->addWidget(button);
    return button;
}
} // namespace

CanvasView::CanvasView(QWidget *parent)
    : QWidget(parent)
{
    theme_ = Themes::all().front();
    setMinimumHeight(120);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
}

void CanvasView::setTheme(const Theme &theme)
{
    theme_ = theme;
    update();
}

void CanvasView::setCanvas(const QStringList &rows, int width, int height)
{
    rows_ = rows;
    width_ = width;
    height_ = height;
    update();
}

void CanvasView::clear()
{
    rows_.clear();
    width_ = height_ = 0;
    update();
}

void CanvasView::wheelEvent(QWheelEvent *event)
{
    if (event->angleDelta().y() == 0) {
        return;
    }
    zoom_ = std::clamp(zoom_ + (event->angleDelta().y() > 0 ? 0.1 : -0.1),
                       0.5, 4.0);
    update();
}

void CanvasView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.fillRect(rect(), theme_.canvas);
    if (rows_.isEmpty() || width_ <= 0 || height_ <= 0) {
        p.setPen(theme_.dim);
        p.setFont(QFont(monoFamily(), 9));
        p.drawText(rect(), Qt::AlignCenter,
                   "Холст METEOR\n//window: 8x6  ·  (draw) 2y2x \"*\";");
        return;
    }

    const int margin = 34;
    const int cell = std::max(
        5, std::min(40, int(std::min((width() - 2 * margin) / width_,
                                     (height() - 2 * margin) / height_)
                                * zoom_)));
    const int contentW = cell * width_;
    const int contentH = cell * height_;
    const int x0 = (width() - contentW) / 2;
    const int y0 = (height() - contentH) / 2;

    // Координатная сетка: каждая клетка — ровно один шаг курсора.
    p.setPen(QPen(Themes::mix(theme_.canvas, theme_.accent, 0.22), 1));
    for (int x = 0; x <= width_; ++x) {
        p.drawLine(x0 + x * cell, y0, x0 + x * cell, y0 + contentH);
    }
    for (int y = 0; y <= height_; ++y) {
        p.drawLine(x0, y0 + y * cell, x0 + contentW, y0 + y * cell);
    }

    // Подписи осей X и Y.
    if (cell >= 9) {
        p.setPen(theme_.dim);
        p.setFont(QFont(monoFamily(), 7));
        for (int x = 0; x < width_; ++x) {
            p.drawText(QRect(x0 + x * cell, y0 - 16, cell, 14),
                       Qt::AlignCenter, QString::number(x));
        }
        for (int y = 0; y < height_; ++y) {
            p.drawText(QRect(x0 - 26, y0 + y * cell, 22, cell),
                       Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(y));
        }
    }

    p.setPen(theme_.text);
    p.setFont(QFont(monoFamily(), std::max(7, cell * 2 / 3)));
    for (int row = 0; row < rows_.size() && row < height_; ++row) {
        const QString &line = rows_[row];
        const QVector<uint> cells = line.toUcs4();
        for (int col = 0; col < cells.size() && col < width_; ++col) {
            if (cells[col] != ' ') {
                const char32_t codepoint = cells[col];
                p.drawText(QRect(x0 + col * cell, y0 + row * cell,
                                 cell, cell),
                           Qt::AlignCenter,
                           QString::fromUcs4(&codepoint, 1));
            }
        }
    }

    p.setPen(theme_.dim);
    p.setFont(QFont(monoFamily(), 7));
    p.drawText(rect().adjusted(8, 8, -8, -8),
               Qt::AlignRight | Qt::AlignBottom,
               QString("%1 × %2  ·  координаты X/Y")
                   .arg(width_).arg(height_));
}

Workspace::Workspace(QWidget *parent)
    : QWidget(parent)
{
    theme_ = Themes::all().front();
    setObjectName("Workspace");
    buildUi();

    // Снег — отдельный прозрачный слой поверх интерфейса. Он не принимает
    // мышь и включается только для сезонной темы New Year.
    snow_ = new SnowOverlay(this);
    snow_->setGeometry(rect());
    snow_->setActive(theme_.live);
    snow_->raise();

    runner_ = new MeteorRunner(this);
    connect(runner_, &MeteorRunner::output, this,
            [this](const QString &text) { appendTerminal(text, theme_.text); });
    connect(runner_, &MeteorRunner::inputRequested, this, [this] {
        // Сначала показываем панель и вкладку терминала, потом фокусируем
        // строку ввода: иначе переключение вкладки может украсть фокус.
        showPanel(true);
        bottomTabs_->setCurrentIndex(0);
        showInput();
        terminalState_->setText("Ожидает ввод");
        statusLabel_->setText("Ожидает ввод…");
    });
    connect(runner_, &MeteorRunner::clearTerminal,
            this, &Workspace::clearTerminal);
    connect(runner_, &MeteorRunner::canvasReady, this,
            [this](const QStringList &rows, int width, int height) {
                canvas_->setCanvas(rows, width, height);
                canvasReady_ = true;
            });
    connect(runner_, &MeteorRunner::problem, this,
            [this](const QString &message, int line, int column) {
                openProblem(message, line, column);
            });
    connect(runner_, &MeteorRunner::finished, this,
            [this](const QString &status, double elapsed) {
                finishRun(status, elapsed);
            });

    setRunningState(false);
    terminal_->setPlainText(
        "F5 — запустить программу\n\nВывод появится здесь");
    QTextCursor cursor = terminal_->textCursor();
    QTextCharFormat fmt;
    fmt.setForeground(theme_.dim);
    cursor.select(QTextCursor::Document);
    cursor.mergeCharFormat(fmt);
    terminalPlaceholder_ = true;

    auto *closeShortcut = new QShortcut(QKeySequence::Close, this);
    connect(closeShortcut, &QShortcut::activated, this, [this] {
        if (tabs_->count() > 0) {
            closeTab(tabs_->currentIndex());
        }
    });

    showWelcome();
}

void Workspace::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *body = new QHBoxLayout;
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);

    auto *activity = new QFrame;
    activity->setObjectName("ActivityBar");
    activity->setFixedWidth(46);
    auto *activityLayout = new QVBoxLayout(activity);
    activityLayout->setContentsMargins(4, 6, 4, 8);
    activityLayout->setSpacing(4);

    // Кликабельный логотип MetCode Air — открывает главную (Welcome) вкладку.
    activityLogo_ = new QToolButton;
    activityLogo_->setObjectName("ActivityLogo");
    activityLogo_->setFixedSize(30, 30);
    activityLogo_->setIconSize(QSize(26, 26));
    activityLogo_->setIcon(QIcon(logoPixmap(":/assets/app-mark.png", 26, theme_.dark)));
    activityLogo_->setToolTip("Главная / Welcome");
    activityLogo_->setCursor(Qt::PointingHandCursor);
    connect(activityLogo_, &QToolButton::clicked, this, &Workspace::showWelcome);
    activityLayout->addWidget(activityLogo_, 0, Qt::AlignHCenter);
    activityLayout->addSpacing(4);

    auto makeActivity = [activity, activityLayout](ActivityButton::Kind kind,
                                                   const QString &tip) {
        auto *button = new ActivityButton(kind, tip, activity);
        activityLayout->addWidget(button);
        return button;
    };
    activityExplorer_ = makeActivity(ActivityButton::Kind::Explorer,
                                     "Explorer");
    activitySearch_ = makeActivity(ActivityButton::Kind::Search, "Search");
    auto *activitySource = makeActivity(ActivityButton::Kind::Source,
                                        "Source Control");
    activityRun_ = makeActivity(ActivityButton::Kind::Run, "Run");
    auto *activityExtensions = makeActivity(ActivityButton::Kind::Extensions,
                                            "Extensions");
    activityLayout->addStretch(1);
    auto *activityLibraries = makeActivity(ActivityButton::Kind::Libraries,
                                           "Libraries (locked)");
    auto *activityGithub = makeActivity(ActivityButton::Kind::GitHub, "GitHub");
    auto *activitySettings = makeActivity(ActivityButton::Kind::Settings,
                                          "Theme");
    auto *activityAccount = makeActivity(ActivityButton::Kind::Account,
                                         "About MetCode Air");

    connect(activityExplorer_, &QToolButton::clicked, this, [this] {
        if (sidebar_->isVisible() && sideStack_->currentIndex() == 0) {
            sidebar_->setVisible(false);
        } else {
            sidebar_->setVisible(true);
            showSidebarPage(0);
        }
    });
    connect(activitySearch_, &QToolButton::clicked, this, [this] {
        sidebar_->setVisible(true);
        showSidebarPage(1);
        focusSearch();
    });
    connect(activitySource, &QToolButton::clicked, this, [this] {
        sidebar_->setVisible(true);
        showSidebarPage(2);
    });
    connect(activityRun_, &QToolButton::clicked, this, &Workspace::runCurrent);
    connect(activityExtensions, &QToolButton::clicked, this, [this] {
        QMessageBox::information(
            this, "MetCode Air",
            "Расширения появятся позже.\n"
            "Сейчас доступны METEOR и будущий MetScript.");
    });
    connect(activityLibraries, &QToolButton::clicked, this, [this] {
        QMessageBox::information(
            this, "Libraries",
            "Библиотеки будут доступны в следующем обновлении");
    });
    connect(activityGithub, &QToolButton::clicked, this, [this] {
        QDesktopServices::openUrl(QUrl(githubUrl_));
    });
    connect(activitySettings, &QToolButton::clicked, this,
            &Workspace::themeRequested);
    connect(activityAccount, &QToolButton::clicked, this, [this] {
        QMessageBox::about(
            this, "MetCode Air",
            "MetCode Air 3.2.0 · METEOR 2.4\n\n"
            "C++20 / Qt 6 · нативный METEOR runtime\n"
            "METEOR · MetScript\n\ncode. easy.");
    });

    body->addWidget(activity);

    sidebar_ = new QFrame;
    sidebar_->setObjectName("Sidebar");
    sidebar_->setMinimumWidth(210);
    sidebar_->setMaximumWidth(340);
    auto *sidebarLayout = new QVBoxLayout(sidebar_);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);
    sideStack_ = new QStackedWidget;
    explorerPage_ = makeExplorerPage();
    searchPage_ = makeSearchPage();
    placeholderPage_ = makePlaceholderPage();
    sideStack_->addWidget(explorerPage_);
    sideStack_->addWidget(searchPage_);
    sideStack_->addWidget(placeholderPage_);
    sidebarLayout->addWidget(sideStack_);
    body->addWidget(sidebar_);

    auto *rightSplit = new QSplitter(Qt::Vertical);
    rightSplit->setChildrenCollapsible(false);
    rightSplit->setHandleWidth(1);

    auto *editorArea = new QWidget;
    editorArea->setObjectName("Surface");
    auto *editorLayout = new QVBoxLayout(editorArea);
    editorLayout->setContentsMargins(0, 0, 0, 0);
    editorLayout->setSpacing(0);
    tabs_ = new QTabWidget;
    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    tabs_->setIconSize(QSize(14, 14));
    connect(tabs_, &QTabWidget::tabCloseRequested, this, &Workspace::closeTab);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) {
        updateCursorInfo();
        updateStatusFile();
    });
    editorLayout->addWidget(tabs_, 1);
    rightSplit->addWidget(editorArea);

    panel_ = new QWidget;
    panel_->setObjectName("Panel");
    auto *panelLayout = new QVBoxLayout(panel_);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(0);
    bottomTabs_ = new QTabWidget;
    bottomTabs_->setDocumentMode(true);
    bottomTabs_->addTab(makeTerminalPage(), "Терминал");
    canvas_ = new CanvasView;
    canvas_->setTheme(theme_);
    bottomTabs_->addTab(canvas_, "Холст");
    problems_ = new QListWidget;
    problems_->setWordWrap(true);
    connect(problems_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
                gotoLine(item->data(Qt::UserRole).toInt(),
                         item->data(Qt::UserRole + 1).toInt());
            });
    bottomTabs_->addTab(problems_, "Проблемы");
    panelLayout->addWidget(bottomTabs_, 1);
    rightSplit->addWidget(panel_);
    rightSplit->setSizes({610, 210});
    body->addWidget(rightSplit, 1);

    // Правая панель MetCode Air: проект, таймеры, погода и Ascii-питомец.
    airPanel_ = new QFrame;
    airPanel_->setObjectName("AirPanel");
    airPanel_->setFixedWidth(292);
    auto *airLayout = new QVBoxLayout(airPanel_);
    airLayout->setContentsMargins(8, 8, 8, 8);
    airLayout->setSpacing(7);

    auto *airHeader = new QHBoxLayout;
    auto *airTitle = makeLabel("METCODE AIR", "AirSection");
    airHeader->addWidget(airTitle);
    airHeader->addWidget(makeLabel("v3.2", "CardBadge"));
    airHeader->addStretch();
    auto *closeAir = new QToolButton;
    closeAir->setObjectName("AirMini");
    closeAir->setText("×");
    closeAir->setToolTip("Скрыть панель");
    connect(closeAir, &QToolButton::clicked, this,
            [this] { airPanel_->setVisible(false); });
    airHeader->addWidget(closeAir);
    airLayout->addLayout(airHeader);

    airLayout->addWidget(makeLabel("ПРОЕКТ", "AirTitle"));
    airProject_ = makeLabel("Папка не открыта", "AirMuted");
    airProject_->setContentsMargins(2, 2, 2, 0);
    airLayout->addWidget(airProject_);

    airTree_ = new QTreeView;
    airTree_->setObjectName("AirTree");
    airTree_->setModel(fileModel_);
    airTree_->setHeaderHidden(true);
    airTree_->setIndentation(10);
    airTree_->setIconSize(QSize(13, 13));
    airTree_->setMaximumHeight(118);
    for (int column = 1; column < 4; ++column) {
        airTree_->hideColumn(column);
    }
    airTree_->setVisible(false);
    airLayout->addWidget(airTree_);
    connect(airTree_, &QTreeView::doubleClicked, this,
            [this](const QModelIndex &index) {
                const QString path = fileModel_->filePath(index);
                if (QFileInfo(path).isFile()) {
                    openFile(path);
                }
            });

    timersWidget_ = new TimersWidget;
    weatherWidget_ = new TimeWeatherWidget;
    petWidget_ = new AsciiPetWidget;
    airLayout->addWidget(timersWidget_);
    airLayout->addWidget(weatherWidget_);
    airLayout->addWidget(petWidget_);
    airLayout->addStretch(1);
    body->addWidget(airPanel_);

    // Питомец реагирует на клавиатуру и мышь во всём приложении.
    qApp->installEventFilter(this);

    root->addLayout(body, 1);

    auto *statusBar = new QFrame;
    statusBar->setObjectName("StatusBar");
    statusBar->setFixedHeight(23);
    auto *status = new QHBoxLayout(statusBar);
    status->setContentsMargins(7, 0, 8, 0);
    status->setSpacing(9);
    status->addWidget(makeLabel("MetCode", "StatusText"));
    statusLabel_ = makeLabel("Готово", "StatusText");
    fileLabel_ = makeLabel("—", "StatusText");
    status->addWidget(statusLabel_);
    status->addWidget(makeLabel("·", "StatusText"));
    status->addWidget(fileLabel_);
    status->addStretch();
    cursorLabel_ = makeLabel("1 : 1", "StatusText");
    status->addWidget(cursorLabel_);
    status->addWidget(makeLabel("Spaces: 4", "StatusText"));
    status->addWidget(makeLabel("UTF-8", "StatusText"));
    status->addWidget(makeLabel("METEOR", "StatusText"));
    runButton_ = new QToolButton;
    runButton_->setObjectName("StatusButton");
    runButton_->setText("▶");
    runButton_->setToolTip("Запустить (F5)");
    connect(runButton_, &QToolButton::clicked, this, &Workspace::runCurrent);
    status->addWidget(runButton_);
    stopButton_ = new QToolButton;
    stopButton_->setObjectName("StatusButton");
    stopButton_->setText("■");
    stopButton_->setToolTip("Остановить (Shift+F5)");
    connect(stopButton_, &QToolButton::clicked, this, &Workspace::stopRun);
    status->addWidget(stopButton_);
    root->addWidget(statusBar);

    showSidebarPage(0);
    setActiveActivity(activityExplorer_);
    setRunningState(false);
}

QWidget *Workspace::makeExplorerPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *head = new QHBoxLayout;
    head->setContentsMargins(12, 8, 6, 4);
    head->setSpacing(2);
    head->addWidget(makeLabel("EXPLORER", "Section"));
    head->addStretch();
    auto *newFile = new QToolButton;
    newFile->setText("＋");
    newFile->setToolTip("Новый файл");
    newFile->setCursor(Qt::PointingHandCursor);
    auto *refresh = new QToolButton;
    refresh->setText("⟳");
    refresh->setToolTip("Обновить");
    refresh->setCursor(Qt::PointingHandCursor);
    head->addWidget(newFile);
    head->addWidget(refresh);
    layout->addLayout(head);

    explorerProject_ = makeLabel("", "ProjectName");
    explorerProject_->setContentsMargins(13, 0, 8, 3);
    layout->addWidget(explorerProject_);

    fileModel_ = new QFileSystemModel(this);
    fileModel_->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    fileModel_->setNameFilters({"*.meteor", "*.ms"});
    fileModel_->setNameFilterDisables(false);
    tree_ = new QTreeView;
    tree_->setModel(fileModel_);
    tree_->setHeaderHidden(true);
    tree_->setAnimated(true);
    tree_->setIndentation(12);
    tree_->setIconSize(QSize(14, 14));
    tree_->setUniformRowHeights(true);
    for (int column = 1; column < 4; ++column) {
        tree_->hideColumn(column);
    }
    layout->addWidget(tree_, 1);

    auto *empty = new QWidget;
    auto *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->setContentsMargins(14, 14, 14, 14);
    emptyLayout->addStretch(1);
    auto *emptyTitle = makeLabel("Папка не открыта", "ProjectName");
    emptyTitle->setAlignment(Qt::AlignLeft);
    auto *emptyHint = makeLabel(
        "Открой папку, чтобы увидеть файлы проекта.", "Muted");
    emptyHint->setWordWrap(true);
    auto *open = new QPushButton("Открыть папку");
    open->setObjectName("Accent");
    open->setCursor(Qt::PointingHandCursor);
    emptyLayout->addWidget(emptyTitle);
    emptyLayout->addWidget(emptyHint);
    emptyLayout->addSpacing(10);
    emptyLayout->addWidget(open);
    emptyLayout->addStretch(1);
    layout->addWidget(empty, 1);
    explorerEmpty_ = empty;
    tree_->setVisible(false);
    empty->setVisible(true);

    connect(tree_, &QTreeView::doubleClicked, this,
            [this](const QModelIndex &index) {
                const QString path = fileModel_->filePath(index);
                if (QFileInfo(path).isFile()) {
                    openFile(path);
                }
            });
    connect(newFile, &QToolButton::clicked, this,
            &Workspace::createNewFile);
    connect(refresh, &QToolButton::clicked, this, &Workspace::refreshTree);
    connect(open, &QPushButton::clicked, this,
            &Workspace::openFolderRequested);
    return page;
}

QWidget *Workspace::makeSearchPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);
    layout->addWidget(makeLabel("SEARCH", "Section"));
    searchInput_ = new QLineEdit;
    searchInput_->setPlaceholderText("Search");
    searchInput_->setClearButtonEnabled(true);
    layout->addWidget(searchInput_);
    searchResults_ = new QListWidget;
    searchResults_->setWordWrap(true);
    layout->addWidget(searchResults_, 1);
    connect(searchInput_, &QLineEdit::returnPressed, this, [this] {
        runSearch(searchInput_->text());
    });
    connect(searchResults_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
                const QString path = item->data(Qt::UserRole).toString();
                const int line = item->data(Qt::UserRole + 1).toInt();
                if (!path.isEmpty()) {
                    openFile(path);
                    gotoLine(line, 1);
                }
            });
    return page;
}

QWidget *Workspace::makePlaceholderPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->addWidget(makeLabel("SOURCE CONTROL", "Section"));
    layout->addSpacing(12);
    auto *title = makeLabel("Git integration", "ProjectName");
    auto *hint = makeLabel(
        "Панель управления изменениями появится в следующем обновлении.",
        "Muted");
    hint->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addStretch(1);
    return page;
}

void Workspace::showWelcome()
{
    if (!welcome_) {
        welcome_ = new WelcomePage;
        connect(welcome_, &WelcomePage::newFileRequested, this, [this] {
            if (hasProject()) {
                createNewFile();
            } else {
                emit openFolderRequested();
            }
        });
        connect(welcome_, &WelcomePage::openFileRequested, this,
                &Workspace::openFileDialog);
        connect(welcome_, &WelcomePage::openFolderRequested, this,
                &Workspace::openFolderRequested);
        connect(welcome_, &WelcomePage::newProjectRequested, this,
                &Workspace::newProjectRequested);
        connect(welcome_, &WelcomePage::openRecentRequested, this,
                &Workspace::openRecentRequested);
    }
    if (welcomeIndex_ < 0) {
        welcomeIndex_ = tabs_->insertTab(0, welcome_, "Welcome");
        tabs_->setTabIcon(welcomeIndex_, QIcon(":/assets/app-mark.png"));
    }
    tabs_->setCurrentWidget(welcome_);
}

void Workspace::showDocumentation()
{
    if (!documentation_) {
        documentation_ = new QTextBrowser;
        documentation_->setObjectName("Documentation");
        documentation_->setOpenExternalLinks(true);
        QFile file(":/assets/docs/documentation.md");
        if (file.open(QIODevice::ReadOnly)) {
            documentation_->setMarkdown(QString::fromUtf8(file.readAll()));
            file.close();
        } else {
            documentation_->setPlainText("Документация не найдена.");
        }
    }
    if (documentationIndex_ < 0) {
        documentationIndex_ = tabs_->addTab(documentation_, "Документация");
        tabs_->setTabIcon(documentationIndex_, QIcon(":/assets/app-mark.png"));
    }
    tabs_->setCurrentWidget(documentation_);
    documentation_->verticalScrollBar()->setValue(0);
}

void Workspace::setRecentProjects(const QStringList &paths)
{
    if (!welcome_) {
        showWelcome();
    }
    if (welcome_) {
        welcome_->setRecentProjects(paths);
    }
}

void Workspace::closeAllEditors()
{
    for (int i = tabs_->count() - 1; i >= 0; --i) {
        QWidget *widget = tabs_->widget(i);
        if (widget == welcome_) {
            continue;
        }
        if (widget == documentation_) {
            documentation_ = nullptr;
            documentationIndex_ = -1;
        }
        tabs_->removeTab(i);
        widget->deleteLater();
    }
    if (welcome_ && tabs_->indexOf(welcome_) >= 0) {
        welcomeIndex_ = tabs_->indexOf(welcome_);
    }
}

void Workspace::openFileDialog()
{
    const QString start = projectPath_.isEmpty()
                              ? QDir::homePath()
                              : projectPath_;
    const QString path = QFileDialog::getOpenFileName(
        this, "Открыть файл", start,
        "METEOR (*.meteor *.ms);;Все файлы (*)");
    if (path.isEmpty()) {
        return;
    }
    if (projectPath_.isEmpty()) {
        projectPath_ = QFileInfo(path).absolutePath();
        projectName_ = QFileInfo(projectPath_).fileName();
        fileModel_->setRootPath(projectPath_);
        tree_->setRootIndex(fileModel_->index(projectPath_));
        tree_->setVisible(true);
        explorerEmpty_->setVisible(false);
        explorerProject_->setText(projectName_);
        emit projectTitleChanged(projectName_);
    }
    openFile(path);
}

void Workspace::goToLineDialog()
{
    if (!currentEditor()) {
        return;
    }
    bool ok = false;
    const int line = QInputDialog::getInt(
        this, "Перейти к строке", "Номер строки:", 1, 1,
        currentEditor()->blockCount(), 1, &ok);
    if (ok) {
        gotoLine(line, 1);
    }
}

void Workspace::focusSearch()
{
    if (!searchInput_) {
        return;
    }
    sidebar_->setVisible(true);
    showSidebarPage(1);
    searchInput_->setFocus();
    searchInput_->selectAll();
}

void Workspace::searchProject(const QString &text)
{
    sidebar_->setVisible(true);
    showSidebarPage(1);
    if (!searchInput_) {
        return;
    }
    searchInput_->setText(text);
    runSearch(text);
}

void Workspace::showExplorer()
{
    sidebar_->setVisible(true);
    showSidebarPage(0);
}

void Workspace::clearTerminal()
{
    if (!terminal_) {
        return;
    }
    terminal_->clear();
    terminalPlaceholder_ = true;
}

void Workspace::showSidebarPage(int page)
{
    if (!sideStack_) {
        return;
    }
    sideStack_->setCurrentIndex(page);
    setActiveActivity(page == 0 ? activityExplorer_
                                : (page == 1 ? activitySearch_ : nullptr));
}

void Workspace::setActiveActivity(QToolButton *button)
{
    if (auto *explorer = dynamic_cast<ActivityButton *>(activityExplorer_)) {
        explorer->setActive(button == activityExplorer_);
    }
    if (auto *search = dynamic_cast<ActivityButton *>(activitySearch_)) {
        search->setActive(button == activitySearch_);
    }
}

void Workspace::runSearch(const QString &query)
{
    if (!searchResults_) {
        return;
    }
    searchResults_->clear();
    const QString needle = query.trimmed();
    if (needle.isEmpty()) {
        return;
    }
    if (projectPath_.isEmpty()) {
        searchResults_->addItem("Сначала открой папку проекта");
        return;
    }
    int matches = 0;
    QDirIterator it(projectPath_, {"*.meteor", "*.ms"}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext() && matches < 100) {
        const QString path = it.next();
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }
        const QStringList lines =
            QString::fromUtf8(file.readAll()).split('\n');
        for (int i = 0; i < lines.size() && matches < 100; ++i) {
            if (lines[i].contains(needle, Qt::CaseInsensitive)) {
                const QString relative =
                    QDir(projectPath_).relativeFilePath(path);
                auto *item = new QListWidgetItem(
                    QString("%1:%2  %3").arg(relative).arg(i + 1)
                        .arg(lines[i].trimmed()));
                item->setData(Qt::UserRole, path);
                item->setData(Qt::UserRole + 1, i + 1);
                item->setToolTip(path);
                searchResults_->addItem(item);
                ++matches;
            }
        }
    }
    if (matches == 0) {
        searchResults_->addItem("Ничего не найдено");
    }
}

void Workspace::togglePanel()
{
    showPanel(!panel_->isVisible());
}

void Workspace::toggleAirPanel()
{
    if (!airPanel_) {
        return;
    }
    airPanel_->setVisible(!airPanel_->isVisible());
}

void Workspace::showPanel(bool visible)
{
    if (panel_) {
        panel_->setVisible(visible);
    }
}

void Workspace::buildLegacyUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *topBar = new QFrame;
    topBar->setObjectName("TopBar");
    topBar->setFixedHeight(44);
    auto *top = new QHBoxLayout(topBar);
    top->setContentsMargins(10, 4, 12, 4);
    top->setSpacing(7);

    auto *back = new QToolButton;
    back->setText("←");
    back->setToolTip("К выбору проекта");
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QToolButton::clicked, this, [this] {
        if (running_) {
            stopRun();
        }
        emit backRequested();
    });
    top->addWidget(back);

    topLogo_ = new QLabel;
    topLogo_->setPixmap(logoPixmap(":/assets/app-mark.png", 20, theme_.dark));
    topLogo_->setFixedSize(20, 20);
    top->addWidget(topLogo_);

    projectLabel_ = makeLabel("проект");
    QFont projectFont = projectLabel_->font();
    projectFont.setPointSizeF(9.5);
    projectFont.setWeight(QFont::DemiBold);
    projectLabel_->setFont(projectFont);
    top->addWidget(projectLabel_);

    languageLabel_ = makeLabel("METEOR", "Accent");
    QFont chipFont = languageLabel_->font();
    chipFont.setPointSize(7);
    chipFont.setWeight(QFont::Bold);
    languageLabel_->setFont(chipFont);
    top->addWidget(languageLabel_);

    top->addStretch();

    themeButton_ = new QToolButton;
    themeButton_->setText("Тема");
    themeButton_->setPopupMode(QToolButton::InstantPopup);
    top->addWidget(themeButton_);

    auto *save = new QToolButton;
    save->setText("Сохранить");
    save->setCursor(Qt::PointingHandCursor);
    connect(save, &QToolButton::clicked, this, [this] { saveCurrent(); });
    top->addWidget(save);

    auto *separator = new QFrame;
    separator->setObjectName("Hairline");
    separator->setFixedSize(1, 18);
    top->addWidget(separator);

    runButton_ = new QToolButton;
    runButton_->setObjectName("Accent");
    runButton_->setText("▶  Запустить");
    runButton_->setCursor(Qt::PointingHandCursor);
    connect(runButton_, &QToolButton::clicked, this, &Workspace::runCurrent);
    top->addWidget(runButton_);

    stopButton_ = new QToolButton;
    stopButton_->setText("■  Стоп");
    stopButton_->setCursor(Qt::PointingHandCursor);
    connect(stopButton_, &QToolButton::clicked, this, &Workspace::stopRun);
    top->addWidget(stopButton_);

    root->addWidget(topBar);
    root->addWidget(hairline());

    auto *mainSplit = new QSplitter(Qt::Horizontal);
    mainSplit->setChildrenCollapsible(false);
    mainSplit->setHandleWidth(1);

    auto *sidebar = new QFrame;
    sidebar->setObjectName("Sidebar");
    sidebar->setMinimumWidth(200);
    sidebar->setMaximumWidth(320);
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(10, 10, 6, 8);
    side->setSpacing(5);
    side->addWidget(makeLabel("ПРОЕКТ", "Section"));

    auto *treeHeader = new QHBoxLayout;
    auto *newFile = new QToolButton;
    newFile->setText("+");
    newFile->setToolTip("Новый файл в проекте");
    newFile->setCursor(Qt::PointingHandCursor);
    treeHeader->addStretch();
    treeHeader->addWidget(newFile);
    side->addLayout(treeHeader);

    fileModel_ = new QFileSystemModel(this);
    fileModel_->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    fileModel_->setNameFilters({"*.meteor", "*.ms"});
    fileModel_->setNameFilterDisables(false);
    tree_ = new QTreeView;
    tree_->setModel(fileModel_);
    tree_->setHeaderHidden(true);
    tree_->setAnimated(true);
    tree_->setIndentation(12);
    tree_->setIconSize(QSize(14, 14));
    tree_->setUniformRowHeights(true);
    for (int column = 1; column < 4; ++column) {
        tree_->hideColumn(column);
    }
    side->addWidget(tree_, 1);
    connect(tree_, &QTreeView::doubleClicked, this,
            [this](const QModelIndex &index) {
                const QString path = fileModel_->filePath(index);
                if (QFileInfo(path).isFile()) {
                    openFile(path);
                }
            });
    connect(newFile, &QToolButton::clicked, this,
            &Workspace::createNewFile);

    mainSplit->addWidget(sidebar);

    auto *rightSplit = new QSplitter(Qt::Vertical);
    rightSplit->setChildrenCollapsible(false);
    rightSplit->setHandleWidth(1);

    auto *editorArea = new QWidget;
    editorArea->setObjectName("Surface");
    auto *editorLayout = new QVBoxLayout(editorArea);
    editorLayout->setContentsMargins(0, 0, 0, 0);
    editorLayout->setSpacing(0);
    tabs_ = new QTabWidget;
    tabs_->setDocumentMode(true);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    connect(tabs_, &QTabWidget::tabCloseRequested, this, &Workspace::closeTab);
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int) {
        updateCursorInfo();
        updateStatusFile();
    });
    editorLayout->addWidget(tabs_, 1);
    rightSplit->addWidget(editorArea);

    auto *bottom = new QWidget;
    bottom->setObjectName("Panel");
    auto *bottomLayout = new QVBoxLayout(bottom);
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->setSpacing(0);
    bottomTabs_ = new QTabWidget;
    bottomTabs_->setDocumentMode(true);
    bottomTabs_->addTab(makeTerminalPage(), "Терминал");
    canvas_ = new CanvasView;
    canvas_->setTheme(theme_);
    bottomTabs_->addTab(canvas_, "Холст");
    problems_ = new QListWidget;
    problems_->setWordWrap(true);
    connect(problems_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
                gotoLine(item->data(Qt::UserRole).toInt(),
                         item->data(Qt::UserRole + 1).toInt());
            });
    bottomTabs_->addTab(problems_, "Проблемы");
    bottomLayout->addWidget(bottomTabs_, 1);
    rightSplit->addWidget(bottom);
    rightSplit->setSizes({520, 190});
    mainSplit->addWidget(rightSplit);
    mainSplit->setStretchFactor(0, 0);
    mainSplit->setStretchFactor(1, 1);
    mainSplit->setSizes({212, 1000});
    root->addWidget(mainSplit, 1);

    root->addWidget(hairline());
    auto *statusBar = new QFrame;
    statusBar->setObjectName("Panel");
    statusBar->setFixedHeight(22);
    auto *status = new QHBoxLayout(statusBar);
    status->setContentsMargins(10, 0, 10, 0);
    status->setSpacing(7);
    statusLabel_ = makeLabel("Готово", "Muted");
    fileLabel_ = makeLabel("—", "Dim");
    status->addWidget(statusLabel_);
    status->addWidget(makeLabel("·", "Dim"));
    status->addWidget(fileLabel_);
    status->addStretch();
    cursorLabel_ = makeLabel("1 : 1", "Muted");
    status->addWidget(cursorLabel_);
    status->addWidget(makeLabel("METEOR", "Dim"));
    status->addWidget(makeLabel("UTF-8", "Dim"));
    status->addWidget(makeLabel("LF", "Dim"));
    root->addWidget(statusBar);
}

QWidget *Workspace::makeTerminalPage()
{
    auto *page = new QWidget;
    page->setObjectName("Surface");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(10, 6, 8, 6);
    layout->setSpacing(5);

    auto *head = new QHBoxLayout;
    terminalState_ = makeLabel("● Готово", "Muted");
    head->addWidget(terminalState_);
    head->addStretch();
    auto *clear = new QToolButton;
    clear->setText("Очистить");
    clear->setCursor(Qt::PointingHandCursor);
    connect(clear, &QToolButton::clicked, this,
            [this] { terminal_->clear(); terminalPlaceholder_ = true; });
    head->addWidget(clear);
    layout->addLayout(head);

    terminal_ = new QPlainTextEdit;
    terminal_->setObjectName("Terminal");
    terminal_->setReadOnly(true);
    terminal_->setFrameShape(QFrame::NoFrame);
    terminal_->setFont(QFont(monoFamily(), 9));
    layout->addWidget(terminal_, 1);

    inputRow_ = new QWidget;
    auto *inputLayout = new QHBoxLayout(inputRow_);
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(6);
    auto *prompt = makeLabel("›", "Accent");
    inputLayout->addWidget(prompt);
    input_ = new QLineEdit;
    input_->setPlaceholderText("Ввод для [input]…");
    inputLayout->addWidget(input_, 1);
    sendButton_ = new QPushButton("→");
    sendButton_->setObjectName("Accent");
    sendButton_->setFixedWidth(48);
    sendButton_->setEnabled(false);
    connect(sendButton_, &QPushButton::clicked, this, &Workspace::submitInput);
    connect(input_, &QLineEdit::returnPressed, this, &Workspace::submitInput);
    inputLayout->addWidget(sendButton_);
    inputRow_->setVisible(false);
    input_->setEnabled(false);
    layout->addWidget(inputRow_);
    return page;
}

void Workspace::setTheme(const Theme &theme)
{
    theme_ = theme;
    if (activityLogo_) {
        activityLogo_->setIcon(QIcon(logoPixmap(":/assets/app-mark.png", 26, theme_.dark)));
    }
    if (topLogo_) {
        topLogo_->setPixmap(logoPixmap(":/assets/app-mark.png", 20, theme_.dark));
    }
    for (QToolButton *button : findChildren<QToolButton *>()) {
        if (auto *activity = dynamic_cast<ActivityButton *>(button)) {
            activity->setColors(theme.muted, theme.accent, theme.hover);
        }
    }
    if (canvas_) {
        canvas_->setTheme(theme);
    }
    if (welcome_) {
        welcome_->setTheme(theme);
    }
    if (snow_) {
        snow_->setGeometry(rect());
        snow_->setActive(theme.live);
        if (theme.live) {
            snow_->raise();
        }
    }
    for (int i = 0; i < tabs_->count(); ++i) {
        if (auto *editor = qobject_cast<CodeEditor *>(tabs_->widget(i))) {
            applyEditorTheme(editor);
        }
    }
    if (terminal_ && terminalPlaceholder_) {
        QTextCursor cursor = terminal_->textCursor();
        QTextCharFormat fmt;
        fmt.setForeground(theme_.dim);
        cursor.select(QTextCursor::Document);
        cursor.mergeCharFormat(fmt);
    }
}

void Workspace::applyEditorTheme(CodeEditor *editor)
{
    editor->setTheme(theme_);
}

void Workspace::openProject(const QString &path)
{
    if (running_) {
        stopRun();
    }
    projectPath_ = QDir(path).absolutePath();
    projectName_ = QFileInfo(projectPath_).fileName();
    if (projectName_.isEmpty()) {
        projectName_ = projectPath_;
    }
    explorerProject_->setText(projectName_);
    emit projectTitleChanged(projectName_);

    fileModel_->setRootPath(projectPath_);
    const QModelIndex root = fileModel_->index(projectPath_);
    tree_->setRootIndex(root);
    tree_->expand(root);
    tree_->setVisible(true);
    explorerEmpty_->setVisible(false);
    sidebar_->setVisible(true);
    showSidebarPage(0);
    if (airProject_) {
        airProject_->setText(projectName_);
    }
    if (airTree_) {
        airTree_->setRootIndex(fileModel_->index(projectPath_));
        airTree_->setVisible(true);
    }

    closeAllEditors();
    currentRunPath_.clear();
    runTabIndex_ = -1;

    const QString mainFile = projectPath_ + "/main.meteor";
    if (QFileInfo::exists(mainFile)) {
        openFile(mainFile);
    } else {
        const QStringList files = QDir(projectPath_).entryList(
            {"*.meteor"}, QDir::Files);
        if (!files.isEmpty()) {
            openFile(projectPath_ + "/" + files.front());
        } else {
            showWelcome();
        }
    }
    updateStatusFile();
}

void Workspace::refreshTree()
{
    if (!projectPath_.isEmpty()) {
        fileModel_->setRootPath(projectPath_);
        tree_->setRootIndex(fileModel_->index(projectPath_));
    }
}

void Workspace::createNewFile()
{
    if (projectPath_.isEmpty()) {
        return;
    }
    if (!QFileInfo(projectPath_).isWritable()) {
        QMessageBox::warning(
            this, "MetCode",
            QString("Папка проекта недоступна для записи:\n%1\n\n"
                    "Открой проект в папке, куда у приложения есть доступ "
                    "(например, внутри рабочей папки MetCode).")
                .arg(QDir::toNativeSeparators(projectPath_)));
        return;
    }
    bool ok = false;
    QString name = QInputDialog::getText(
        this, "Новый файл", "Имя файла:", QLineEdit::Normal,
        "new.meteor", &ok);
    if (!ok) {
        return;
    }
    name = name.trimmed();
    if (name.isEmpty() || name != QFileInfo(name).fileName()
        || name == "." || name == "..") {
        QMessageBox::warning(this, "MetCode", "Недопустимое имя файла.");
        return;
    }
    if (QFileInfo(name).suffix().isEmpty()) {
        name += ".meteor";
    }
    const QString path = QDir(projectPath_).filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        QMessageBox::warning(
            this, "MetCode",
            QString("Не удалось создать файл:\n%1\n\n%2\n\n"
                    "Проверь, что папка проекта доступна для записи. "
                    "Если MetCode запущен из рабочей папки-песочницы, "
                    "скопируй его в обычную папку и запусти оттуда.")
                .arg(QDir::toNativeSeparators(path), file.errorString()));
        return;
    }
    file.write("//start\n//console\n//window: 40x12\n\n"
               "(text) \"Новая программа METEOR\"\n\n//end\n");
    file.close();
    refreshTree();
    openFile(path);
}

CodeEditor *Workspace::currentEditor() const
{
    return qobject_cast<CodeEditor *>(tabs_->currentWidget());
}

CodeEditor *Workspace::editorForPath(const QString &path) const
{
    const QString absolute = QFileInfo(path).absoluteFilePath();
    for (int i = 0; i < tabs_->count(); ++i) {
        auto *editor = qobject_cast<CodeEditor *>(tabs_->widget(i));
        if (editor
            && editor->property("filePath").toString() == absolute) {
            return editor;
        }
    }
    return nullptr;
}

void Workspace::openFile(const QString &path)
{
    QFileInfo info(path);
    if (!info.isFile()) {
        return;
    }
    if (CodeEditor *existing = editorForPath(path)) {
        tabs_->setCurrentWidget(existing);
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "MetCode",
                             "Не удалось открыть файл:\n" + path);
        return;
    }
    const QString text = QString::fromUtf8(file.readAll());
    file.close();
    addEditorTab(info.absoluteFilePath(), text);
}

void Workspace::addEditorTab(const QString &path, const QString &text)
{
    auto *editor = new CodeEditor;
    editor->setProperty("filePath", path);
    editor->setPlainText(text);
    editor->document()->setModified(false);
    applyEditorTheme(editor);
    const QString suffix = QFileInfo(path).suffix().toLower();
    editor->setLanguage(suffix == "ms" ? "METSCRIPT" : "METEOR");

    const int index = tabs_->addTab(editor, QFileInfo(path).fileName());
    tabs_->setTabToolTip(index, path);
    tabs_->setCurrentIndex(index);

    connect(editor->document(), &QTextDocument::modificationChanged, this,
            [this, editor](bool) { updateTabTitle(editor); });
    // Если во время выполнения изменить запущенный файл, старый процесс
    // продолжит ждать ввод по старой версии кода. Останавливаем его сразу:
    // иначе UI показывает старый [input] после того, как в редакторе уже
    // написано (text), и кажется, что ввод «завис».
    connect(editor, &QPlainTextEdit::textChanged, this, [this, editor] {
        if (!running_ || runStale_ || editor != currentEditor()) {
            return;
        }
        if (editor->property("filePath").toString() != currentRunPath_
            || editor->toPlainText() == runSource_) {
            return;
        }
        runStale_ = true;
        inputRow_->setVisible(false);
        sendButton_->setEnabled(false);
        stopRun();
        appendTerminal(
            "\n■ Код изменён во время выполнения — запуск остановлен. "
            "Запусти программу заново.\n",
            theme_.muted);
        statusLabel_->setText("Код изменён — запусти заново");
    });
    connect(editor, &CodeEditor::cursorPositionInfo, this,
            [this, editor](int line, int column) {
                if (editor == currentEditor()) {
                    cursorLabel_->setText(QString("%1 : %2").arg(line).arg(column));
                }
            });
    updateTabTitle(editor);
    updateStatusFile();
}

void Workspace::updateTabTitle(CodeEditor *editor)
{
    const int index = tabs_->indexOf(editor);
    if (index < 0) {
        return;
    }
    const QString name = QFileInfo(editor->property("filePath").toString())
                             .fileName();
    tabs_->setTabText(index,
                      name + (editor->document()->isModified() ? "  •" : ""));
}

void Workspace::closeTab(int index)
{
    QWidget *widget = tabs_->widget(index);
    if (widget == welcome_) {
        tabs_->removeTab(index);
        welcomeIndex_ = -1;
        return;
    }
    if (widget == documentation_) {
        tabs_->removeTab(index);
        documentation_->deleteLater();
        documentation_ = nullptr;
        documentationIndex_ = -1;
        return;
    }
    auto *editor = qobject_cast<CodeEditor *>(widget);
    if (!editor) {
        return;
    }
    if (editor->document()->isModified()) {
        auto result = QMessageBox::question(
            this, "Несохранённые изменения",
            "Сохранить изменения в файле?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (result == QMessageBox::Cancel) {
            return;
        }
        if (result == QMessageBox::Save && !saveEditor(editor)) {
            return;
        }
    }
    tabs_->removeTab(index);
    editor->deleteLater();
    updateStatusFile();
}

bool Workspace::saveCurrent()
{
    CodeEditor *editor = currentEditor();
    return editor ? saveEditor(editor) : false;
}

bool Workspace::hasUnsavedDocuments() const
{
    for (int i = 0; i < tabs_->count(); ++i) {
        auto *editor = qobject_cast<CodeEditor *>(tabs_->widget(i));
        if (editor && editor->document()->isModified()) {
            return true;
        }
    }
    return false;
}

bool Workspace::saveAll()
{
    for (int i = 0; i < tabs_->count(); ++i) {
        auto *editor = qobject_cast<CodeEditor *>(tabs_->widget(i));
        if (editor && editor->document()->isModified()
            && !saveEditor(editor)) {
            return false;
        }
    }
    return true;
}

bool Workspace::saveEditor(CodeEditor *editor, bool saveAs)
{
    QString path = editor->property("filePath").toString();
    if (path.isEmpty() || saveAs) {
        path = QFileDialog::getSaveFileName(
            this, "Сохранить файл", path.isEmpty() ? projectPath_ : path,
            "METEOR (*.meteor);;MetScript (*.ms)");
        if (path.isEmpty()) {
            return false;
        }
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "MetCode",
                             "Не удалось сохранить файл:\n" + path);
        return false;
    }
    file.write(editor->toPlainText().toUtf8());
    file.close();
    editor->setProperty("filePath", QFileInfo(path).absoluteFilePath());
    editor->document()->setModified(false);
    const int index = tabs_->indexOf(editor);
    tabs_->setTabText(index, QFileInfo(path).fileName());
    tabs_->setTabToolTip(index, path);
    statusLabel_->setText("Сохранено");
    updateStatusFile();
    refreshTree();
    return true;
}

void Workspace::updateCursorInfo()
{
    CodeEditor *editor = currentEditor();
    if (!editor) {
        cursorLabel_->setText("— : —");
        return;
    }
    const QTextCursor cursor = editor->textCursor();
    cursorLabel_->setText(QString("%1 : %2")
                              .arg(cursor.blockNumber() + 1)
                              .arg(cursor.positionInBlock() + 1));
}

void Workspace::updateStatusFile()
{
    CodeEditor *editor = currentEditor();
    if (!editor) {
        fileLabel_->setText("—");
        return;
    }
    const QString path = editor->property("filePath").toString();
    fileLabel_->setText(QFileInfo(path).fileName());
}

void Workspace::appendTerminal(const QString &text, const QColor &color)
{
    if (text.isEmpty()) {
        return;
    }
    if (terminalPlaceholder_) {
        terminal_->clear();
        terminalPlaceholder_ = false;
    }
    QTextCursor cursor = terminal_->textCursor();
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat fmt;
    if (color.isValid()) {
        fmt.setForeground(color);
    }
    cursor.insertText(text, fmt);
    terminal_->setTextCursor(cursor);
    terminal_->ensureCursorVisible();
}

void Workspace::runCurrent()
{
    if (running_) {
        return;
    }
    CodeEditor *editor = currentEditor();
    if (!editor) {
        statusLabel_->setText("Нет открытого файла");
        return;
    }
    currentRunPath_ = editor->property("filePath").toString();
    runTabIndex_ = tabs_->currentIndex();
    runSource_ = editor->toPlainText();
    runStale_ = false;
    canvasReady_ = false;
    canvas_->clear();
    problems_->clear();
    bottomTabs_->setCurrentIndex(0);
    terminal_->clear();
    terminalPlaceholder_ = false;
    terminalState_->setText("● Выполняется");
    appendTerminal("▶ Запуск " + QFileInfo(currentRunPath_).fileName() + "\n",
                   theme_.dim);
    inputRow_->setVisible(false);
    setRunningState(true);
    statusLabel_->setText("Выполняется…");
    runner_->run(editor->toPlainText());
}

void Workspace::stopRun()
{
    if (!running_) {
        return;
    }
    runner_->stop();
    appendTerminal("\n■ Останавливаю…\n", theme_.muted);
    statusLabel_->setText("Остановка…");
    stopButton_->setEnabled(false);
}

void Workspace::setRunningState(bool running)
{
    running_ = running;
    if (runButton_) {
        runButton_->setVisible(!running);
    }
    if (stopButton_) {
        stopButton_->setVisible(running);
        stopButton_->setEnabled(running);
    }
    if (auto *activity = dynamic_cast<ActivityButton *>(activityRun_)) {
        activity->setActive(running);
    }
}

void Workspace::showInput()
{
    if (!running_ || runStale_) {
        return;
    }
    inputRow_->setVisible(true);
    input_->setEnabled(true);
    input_->clear();
    input_->setFocus(Qt::OtherFocusReason);
    sendButton_->setEnabled(true);
    terminalState_->setText("● Ожидает ввод");
}

void Workspace::submitInput()
{
    if (!running_ || !inputRow_->isVisible()) {
        return;
    }
    const QString value = input_->text();
    input_->clear();
    inputRow_->setVisible(false);
    sendButton_->setEnabled(false);
    terminalState_->setText("● Выполняется");
    appendTerminal(value + "\n", theme_.accent);
    runner_->submitInput(value);
    statusLabel_->setText("Выполняется…");
}

void Workspace::finishRun(const QString &status, double elapsed)
{
    setRunningState(false);
    inputRow_->setVisible(false);
    const QString time = QString::number(elapsed, 'f', 2);
    if (status == "error") {
        terminalState_->setText("● Ошибка");
        statusLabel_->setText("Ошибка · " + time + " с");
        bottomTabs_->setCurrentIndex(2);
    } else if (status == "stopped") {
        if (runStale_) {
            terminalState_->setText("● Код изменён");
            statusLabel_->setText("Код изменён — запусти заново");
        } else {
            terminalState_->setText("■ Остановлено");
            statusLabel_->setText("Остановлено");
            appendTerminal("\n■ Выполнение остановлено.\n", theme_.muted);
        }
    } else {
        terminalState_->setText("● Готово");
        statusLabel_->setText("Готово · " + time + " с");
        if (canvasReady_) {
            bottomTabs_->setCurrentIndex(1);
        }
    }
}

void Workspace::openProblem(const QString &message, int line, int column)
{
    auto *item = new QListWidgetItem(message);
    item->setForeground(theme_.error);
    item->setData(Qt::UserRole, line);
    item->setData(Qt::UserRole + 1, column);
    problems_->addItem(item);
    QString location = message;
    if (line > 0) {
        location += QString("  [%1:%2]").arg(line).arg(column);
    }
    appendTerminal("\n" + location + "\n", theme_.error);
}

void Workspace::gotoLine(int line, int column)
{
    CodeEditor *editor = currentEditor();
    if (!editor || line <= 0) {
        return;
    }
    QTextCursor cursor(editor->document()->findBlockByNumber(line - 1));
    cursor.movePosition(QTextCursor::Right, QTextCursor::MoveAnchor,
                        std::max(0, column - 1));
    editor->setTextCursor(cursor);
    editor->centerCursor();
    editor->setFocus();
}

void Workspace::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (snow_) {
        snow_->setGeometry(rect());
        if (snow_->isActive()) {
            snow_->raise();
        }
    }
}

bool Workspace::eventFilter(QObject *watched, QEvent *event)
{
    // Любая активность пользователя будит Ascii-питомца.
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::MouseButtonPress:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
        if (petWidget_) {
            petWidget_->notifyActivity();
        }
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void Workspace::closeEvent(QCloseEvent *event)
{
    if (running_) {
        stopRun();
    }
    event->accept();
}
