#include "mainwindow.h"

#include "logo.h"
#include "workspace.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QCursor>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPlainTextEdit>
#include <QSettings>
#include <QShortcut>
#include <QStandardPaths>
#include <QTextEdit>
#include <QTime>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <functional>

#ifdef Q_OS_WIN
#include <dwmapi.h>
#include <windows.h>
#endif

namespace {

QString projectTemplate()
{
    return QStringLiteral(
        "//start\n"
        "//console\n"
        "//window: 8x6\n\n"
        "(text) \"Новый проект METEOR\"\n"
        "(draw) 2y2x \"★\";\n"
        "(draw) 2y4x \"MetCode\";\n\n"
        "//end\n");
}

QString settingsPath()
{
    return QCoreApplication::applicationDirPath() + "/metcode.ini";
}

QSettings makeSettings()
{
    return QSettings(settingsPath(), QSettings::IniFormat);
}

QAction *menuAction(QMenu *menu, const QString &text, QObject *context,
                    std::function<void()> callback,
                    const QKeySequence &shortcut = QKeySequence())
{
    auto *action = menu->addAction(text);
    if (!shortcut.isEmpty()) {
        action->setShortcut(shortcut);
    }
    QObject::connect(action, &QAction::triggered, context,
                     [callback = std::move(callback)] { callback(); });
    return action;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("MetCode Air — Welcome");
    setWindowIcon(QIcon(":/assets/app-logo.png"));
    resize(1420, 900);
    setMinimumSize(1000, 640);

    themes_ = Themes::all();
    workspace_ = new Workspace;

    buildChrome();
    buildThemeMenu();
    buildMenus();
    loadSettings();
    applyTheme(themeIndex_);
    if (liveTheme_) {
        applyLiveTheme();
    }
    workspace_->setRecentProjects(recentProjects_);
    workspace_->showWelcome();

    liveTimer_ = new QTimer(this);
    liveTimer_->setInterval(60 * 1000);
    connect(liveTimer_, &QTimer::timeout, this, &MainWindow::applyLiveTheme);
    if (liveTheme_) {
        liveTimer_->start();
    }

    connect(workspace_, &Workspace::openFolderRequested, this,
            &MainWindow::openFolder);
    connect(workspace_, &Workspace::newProjectRequested, this,
            &MainWindow::createProject);
    connect(workspace_, &Workspace::openRecentRequested, this,
            &MainWindow::openRecent);
    connect(workspace_, &Workspace::themeRequested, this,
            &MainWindow::showThemeMenu);
    connect(workspace_, &Workspace::projectTitleChanged, this,
            [this](const QString &title) {
                setWindowTitle(title + " — MetCode Air");
                search_->setPlaceholderText("Search " + title);
            });

    QTimer::singleShot(30, this,
                       [this] { setDarkTitleBar(themes_[themeIndex_].dark); });
}

void MainWindow::buildChrome()
{
    auto *central = new QWidget;
    central->setObjectName("Root");
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *chrome = new QWidget;
    chrome->setObjectName("TitleBar");
    chrome->setFixedHeight(34);
    auto *bar = new QHBoxLayout(chrome);
    bar->setContentsMargins(6, 0, 8, 0);
    bar->setSpacing(6);

    brandLogo_ = new QLabel;
    brandLogo_->setFixedSize(18, 18);
    brandLogo_->setPixmap(logoPixmap(":/assets/app-mark.png", 18, true));
    bar->addWidget(brandLogo_);

    menuBar_ = new QMenuBar;
    menuBar_->setNativeMenuBar(false);
    menuBar_->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    bar->addWidget(menuBar_);

    bar->addStretch(1);

    search_ = new QLineEdit;
    search_->setObjectName("CommandSearch");
    search_->setPlaceholderText("Search [project]");
    search_->setClearButtonEnabled(true);
    search_->setFixedWidth(430);
    connect(search_, &QLineEdit::returnPressed, this, [this] {
        const QString query = search_->text().trimmed();
        if (!query.isEmpty()) {
            workspace_->searchProject(query);
        }
    });
    bar->addWidget(search_);

    bar->addStretch(1);

    runButton_ = new QToolButton;
    runButton_->setObjectName("TopIcon");
    runButton_->setText("▶");
    runButton_->setToolTip("Run (F5)");
    runButton_->setCursor(Qt::PointingHandCursor);
    connect(runButton_, &QToolButton::clicked, this,
            &MainWindow::runCurrentProject);
    bar->addWidget(runButton_);

    root->addWidget(chrome);
    root->addWidget(workspace_, 1);
    setCentralWidget(central);
}

void MainWindow::buildMenus()
{
    auto *file = menuBar_->addMenu("File");
    menuAction(file, "New File...", this, [this] {
        if (workspace_->hasProject()) {
            workspace_->newFile();
        } else {
            openFolder();
        }
    }, QKeySequence::New);
    menuAction(file, "Open File...", this, [this] {
        workspace_->openFileDialog();
    }, QKeySequence::Open);
    menuAction(file, "Open Folder...", this, [this] { openFolder(); },
               QKeySequence("Ctrl+K, Ctrl+O"));
    menuAction(file, "New Project...", this, [this] { createProject(); });
    auto *recent = file->addMenu("Open Recent");
    connect(recent, &QMenu::aboutToShow, this, [this, recent] {
        recent->clear();
        if (recentProjects_.isEmpty()) {
            auto *empty = recent->addAction("No recent projects");
            empty->setEnabled(false);
            return;
        }
        for (const QString &path : recentProjects_) {
            const QString name = QFileInfo(path).fileName();
            QAction *action = recent->addAction(name);
            action->setToolTip(path);
            connect(action, &QAction::triggered, this,
                    [this, path] { openRecent(path); });
        }
    });
    file->addSeparator();
    menuAction(file, "Save", this, [this] { workspace_->saveCurrent(); },
               QKeySequence::Save);
    menuAction(file, "Save All", this, [this] { workspace_->saveAll(); },
               QKeySequence("Ctrl+Alt+S"));
    file->addSeparator();
    menuAction(file, "Exit", this, [this] { close(); }, QKeySequence::Quit);

    auto *edit = menuBar_->addMenu("Edit");
    menuAction(edit, "Undo", this, [this] {
        if (auto *widget = qApp->focusWidget()) {
            if (auto *editor = qobject_cast<QPlainTextEdit *>(widget)) {
                editor->undo();
            } else if (auto *line = qobject_cast<QLineEdit *>(widget)) {
                line->undo();
            }
        }
    }, QKeySequence::Undo);
    menuAction(edit, "Redo", this, [this] {
        if (auto *widget = qApp->focusWidget()) {
            if (auto *editor = qobject_cast<QPlainTextEdit *>(widget)) {
                editor->redo();
            } else if (auto *line = qobject_cast<QLineEdit *>(widget)) {
                line->redo();
            }
        }
    }, QKeySequence::Redo);
    edit->addSeparator();
    menuAction(edit, "Cut", this, [this] {
        if (auto *widget = qApp->focusWidget()) {
            if (auto *editor = qobject_cast<QPlainTextEdit *>(widget)) {
                editor->cut();
            } else if (auto *line = qobject_cast<QLineEdit *>(widget)) {
                line->cut();
            }
        }
    }, QKeySequence::Cut);
    menuAction(edit, "Copy", this, [this] {
        if (auto *widget = qApp->focusWidget()) {
            if (auto *editor = qobject_cast<QPlainTextEdit *>(widget)) {
                editor->copy();
            } else if (auto *line = qobject_cast<QLineEdit *>(widget)) {
                line->copy();
            }
        }
    }, QKeySequence::Copy);
    menuAction(edit, "Paste", this, [this] {
        if (auto *widget = qApp->focusWidget()) {
            if (auto *editor = qobject_cast<QPlainTextEdit *>(widget)) {
                editor->paste();
            } else if (auto *line = qobject_cast<QLineEdit *>(widget)) {
                line->paste();
            }
        }
    }, QKeySequence::Paste);

    auto *selection = menuBar_->addMenu("Selection");
    menuAction(selection, "Select All", this, [this] {
        if (auto *widget = qApp->focusWidget()) {
            if (auto *editor = qobject_cast<QPlainTextEdit *>(widget)) {
                editor->selectAll();
            } else if (auto *line = qobject_cast<QLineEdit *>(widget)) {
                line->selectAll();
            }
        }
    }, QKeySequence::SelectAll);

    auto *view = menuBar_->addMenu("View");
    menuAction(view, "Explorer", this, [this] { workspace_->showExplorer(); },
               QKeySequence("Ctrl+Shift+E"));
    menuAction(view, "Search", this, [this] { workspace_->focusSearch(); },
               QKeySequence("Ctrl+Shift+F"));
    menuAction(view, "Welcome", this, [this] { workspace_->showWelcome(); });
    view->addSeparator();
    menuAction(view, "Toggle Panel", this, [this] { workspace_->togglePanel(); },
               QKeySequence("Ctrl+J"));
    menuAction(view, "Air Panel", this, [this] { workspace_->toggleAirPanel(); },
               QKeySequence("Ctrl+Alt+A"));
    view->addMenu(themeMenu_);
    liveThemeAction_ = view->addAction("Live Theme");
    liveThemeAction_->setCheckable(true);
    connect(liveThemeAction_, &QAction::toggled, this, [this](bool checked) {
        setLiveTheme(checked);
    });

    auto *go = menuBar_->addMenu("Go");
    menuAction(go, "Go to Line...", this,
               [this] { workspace_->goToLineDialog(); }, QKeySequence("Ctrl+G"));
    menuAction(go, "Go to File...", this, [this] {
        search_->setFocus();
        search_->selectAll();
    }, QKeySequence("Ctrl+P"));

    auto *run = menuBar_->addMenu("Run");
    menuAction(run, "Run", this, [this] { runCurrentProject(); },
               QKeySequence("F5"));
    menuAction(run, "Stop", this, [this] { workspace_->stopProject(); },
               QKeySequence("Shift+F5"));

    auto *terminal = menuBar_->addMenu("Terminal");
    menuAction(terminal, "Toggle Panel", this,
               [this] { workspace_->togglePanel(); });
    menuAction(terminal, "Clear Terminal", this,
               [this] { workspace_->clearTerminal(); });

    auto *help = menuBar_->addMenu("Help");
    menuAction(help, "Документация", this,
               [this] { workspace_->showDocumentation(); },
               QKeySequence("F1"));
    menuAction(help, "Welcome", this, [this] { workspace_->showWelcome(); });
    menuAction(help, "About MetCode", this, [this] {
        QMessageBox::about(
            this, "About MetCode Air",
            "MetCode Air 3.2.0 · METEOR 2.4\n\n"
            "C++20 / Qt 6 · нативный METEOR runtime\n"
            "METEOR · MetScript\n\ncode. easy.");
    });
}

void MainWindow::buildThemeMenu()
{
    themeMenu_ = new QMenu("Theme", this);
    themeGroup_ = new QActionGroup(this);
    themeGroup_->setExclusive(true);
    for (int i = 0; i < themes_.size(); ++i) {
        const Theme &theme = themes_[i];
        QPixmap swatch(14, 14);
        swatch.fill(Qt::transparent);
        QPainter painter(&swatch);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        if (theme.live) {
            // Новогодняя тема — зелёный/красный кружок.
            painter.setBrush(theme.accent);
            painter.drawPie(QRectF(1, 1, 12, 12), 90 * 16, 180 * 16);
            painter.setBrush(theme.accentAlt);
            painter.drawPie(QRectF(1, 1, 12, 12), 270 * 16, 180 * 16);
        } else {
            painter.setBrush(theme.accent);
            painter.drawRoundedRect(1, 1, 12, 12, 6, 6);
        }
        painter.end();
        QString label = theme.name;
        if (theme.live) {
            label += QString::fromUtf8("   ❄  LIVE");
        }
        auto *action = themeMenu_->addAction(QIcon(swatch), label);
        action->setCheckable(true);
        action->setData(i);
        if (theme.live) {
            action->setToolTip("Сезонная тема с падающим снегом");
        }
        themeGroup_->addAction(action);
        connect(action, &QAction::triggered, this,
                [this, i] {
                    setLiveTheme(false);
                    applyTheme(i);
                });
    }
}

void MainWindow::showThemeMenu()
{
    themeMenu_->popup(QCursor::pos());
}

void MainWindow::loadSettings()
{
    QSettings settings = makeSettings();
    const QString themeId = settings.value("theme", "newyear").toString();
    themeIndex_ = 0;
    for (int i = 0; i < themes_.size(); ++i) {
        if (themes_[i].id == themeId) {
            themeIndex_ = i;
            break;
        }
    }
    recentProjects_ = settings.value("recentProjects").toStringList();
    liveTheme_ = settings.value("liveTheme", false).toBool();
    workspace_->setGithubUrl(
        settings.value("githubUrl", "https://github.com/").toString());
    if (liveThemeAction_) {
        liveThemeAction_->setChecked(liveTheme_);
    }
    const QByteArray geometry = settings.value("geometry").toByteArray();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    QStringList existing;
    for (const QString &path : recentProjects_) {
        if (QFileInfo(path).isDir()) {
            existing.append(path);
        }
    }
    recentProjects_ = existing.mid(0, 8);
}

void MainWindow::saveSettings()
{
    QSettings settings = makeSettings();
    settings.setValue("theme", themes_[themeIndex_].id);
    settings.setValue("liveTheme", liveTheme_);
    settings.setValue("recentProjects", recentProjects_);
    settings.setValue("geometry", saveGeometry());
    settings.sync();
}

void MainWindow::applyTheme(int index)
{
    if (index < 0 || index >= themes_.size()) {
        return;
    }
    themeIndex_ = index;
    const Theme &theme = themes_[index];
    qApp->setStyleSheet(Themes::styleSheet(theme));
    workspace_->setTheme(theme);
    if (brandLogo_) {
        brandLogo_->setPixmap(logoPixmap(":/assets/app-mark.png", 18, theme.dark));
    }
    for (QAction *action : themeGroup_->actions()) {
        action->setChecked(action->data().toInt() == index);
    }
    setDarkTitleBar(theme.dark);
    QSettings settings = makeSettings();
    settings.setValue("theme", theme.id);
    settings.sync();
}

void MainWindow::setThemeById(const QString &id)
{
    for (int i = 0; i < themes_.size(); ++i) {
        if (themes_[i].id == id) {
            applyTheme(i);
            return;
        }
    }
}

void MainWindow::setLiveTheme(bool enabled)
{
    liveTheme_ = enabled;
    if (liveThemeAction_ && liveThemeAction_->isChecked() != enabled) {
        liveThemeAction_->blockSignals(true);
        liveThemeAction_->setChecked(enabled);
        liveThemeAction_->blockSignals(false);
    }
    if (liveTimer_) {
        if (enabled) {
            liveTimer_->start();
        } else {
            liveTimer_->stop();
        }
    }
    if (enabled) {
        applyLiveTheme();
    }
    QSettings settings = makeSettings();
    settings.setValue("liveTheme", liveTheme_);
    settings.sync();
}

void MainWindow::applyLiveTheme()
{
    if (!liveTheme_) {
        return;
    }
    // В декабре Live Theme выбирает новогоднюю тему со снегом.
    if (QDate::currentDate().month() == 12) {
        setThemeById("newyear");
        return;
    }
    // Утром — свежая мята, днём — фирменный Carbon,
    // вечером — лесной зелёный, ночью — спокойный графит.
    const int hour = QTime::currentTime().hour();
    QString id;
    if (hour >= 6 && hour < 11) {
        id = "mint";
    } else if (hour >= 11 && hour < 17) {
        id = "carbon";
    } else if (hour >= 17 && hour < 22) {
        id = "forest";
    } else {
        id = "graphite";
    }
    setThemeById(id);
}

void MainWindow::setDarkTitleBar(bool dark)
{
#ifdef Q_OS_WIN
    const HWND hwnd = reinterpret_cast<HWND>(winId());
    const BOOL useDark = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
    DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));
    const Theme &theme = themes_[themeIndex_];
    const COLORREF caption = RGB(theme.bg.red(), theme.bg.green(),
                                 theme.bg.blue());
    const COLORREF border = RGB(theme.border.red(), theme.border.green(),
                                theme.border.blue());
    DwmSetWindowAttribute(hwnd, 35, &caption, sizeof(caption));
    DwmSetWindowAttribute(hwnd, 34, &border, sizeof(border));
    const COLORREF text = RGB(theme.text.red(), theme.text.green(),
                              theme.text.blue());
    DwmSetWindowAttribute(hwnd, 36, &text, sizeof(text));
#else
    Q_UNUSED(dark)
#endif
}

void MainWindow::addRecent(const QString &path)
{
    const QString absolute = QDir(path).absolutePath();
    recentProjects_.removeAll(absolute);
    recentProjects_.prepend(absolute);
    while (recentProjects_.size() > 8) {
        recentProjects_.removeLast();
    }
    QSettings settings = makeSettings();
    settings.setValue("recentProjects", recentProjects_);
    settings.sync();
    workspace_->setRecentProjects(recentProjects_);
}

void MainWindow::openProject(const QString &path)
{
    if (!QFileInfo(path).isDir()) {
        QMessageBox::warning(this, "MetCode",
                             "Папка проекта не найдена:\n" + path);
        return;
    }
    if (workspace_->hasUnsavedDocuments()) {
        const auto answer = QMessageBox::question(
            this, "Несохранённые изменения",
            "Сохранить изменения перед открытием другого проекта?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (answer == QMessageBox::Cancel) {
            return;
        }
        if (answer == QMessageBox::Save && !workspace_->saveAll()) {
            return;
        }
    }
    workspace_->openProject(path);
    setWindowTitle(QFileInfo(path).fileName() + " — MetCode Air");
    search_->setPlaceholderText("Search " + QFileInfo(path).fileName());
    addRecent(path);
}

void MainWindow::openPath(const QString &path)
{
    openProject(path);
}

void MainWindow::showDocumentation()
{
    workspace_->showDocumentation();
}

void MainWindow::runCurrentProject()
{
    workspace_->runProject();
}

void MainWindow::openRecent(const QString &path)
{
    openProject(path);
}

void MainWindow::createProject()
{
    const QString parent = QFileDialog::getExistingDirectory(
        this, "Где создать проект?",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    if (parent.isEmpty()) {
        return;
    }
    bool ok = false;
    QString name = QInputDialog::getText(
        this, "Новый проект METEOR", "Имя проекта:", QLineEdit::Normal,
        "MeteorProject", &ok);
    if (!ok || name.trimmed().isEmpty()) {
        return;
    }
    name = name.trimmed();
    if (name != QFileInfo(name).fileName()) {
        QMessageBox::warning(this, "MetCode", "Недопустимое имя проекта.");
        return;
    }
    QDir dir(parent);
    if (!dir.mkdir(name)) {
        QMessageBox::warning(this, "MetCode",
                             "Не удалось создать папку проекта.");
        return;
    }
    const QString projectPath = dir.filePath(name);
    QFile file(projectPath + "/main.meteor");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(projectTemplate().toUtf8());
        file.close();
    }
    openProject(projectPath);
}

void MainWindow::openFolder()
{
    const QString path = QFileDialog::getExistingDirectory(
        this, "Открыть папку проекта",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    if (!path.isEmpty()) {
        openProject(path);
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (workspace_->hasUnsavedDocuments()) {
        const auto answer = QMessageBox::question(
            this, "Несохранённые изменения",
            "Сохранить изменения перед выходом?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (answer == QMessageBox::Cancel) {
            event->ignore();
            return;
        }
        if (answer == QMessageBox::Save && !workspace_->saveAll()) {
            event->ignore();
            return;
        }
    }
    saveSettings();
    event->accept();
}
