#pragma once

#include <QList>
#include <QMainWindow>
#include <QStringList>

#include "theme.h"

class QAction;
class QActionGroup;
class QLabel;
class QLineEdit;
class QMenu;
class QMenuBar;
class QTimer;
class QToolButton;
class Workspace;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    void openPath(const QString &path);
    void runCurrentProject();
    void setThemeById(const QString &id);
    void showDocumentation();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildChrome();
    void buildMenus();
    void buildThemeMenu();
    void applyTheme(int index);
    void openProject(const QString &path);
    void openRecent(const QString &path);
    void createProject();
    void openFolder();
    void addRecent(const QString &path);
    void loadSettings();
    void saveSettings();
    void setDarkTitleBar(bool dark);
    void showThemeMenu();
    void applyLiveTheme();
    void setLiveTheme(bool enabled);

    Workspace *workspace_ = nullptr;
    QMenuBar *menuBar_ = nullptr;
    QLabel *brandLogo_ = nullptr;
    QLineEdit *search_ = nullptr;
    QToolButton *runButton_ = nullptr;
    QMenu *themeMenu_ = nullptr;
    QActionGroup *themeGroup_ = nullptr;
    QAction *liveThemeAction_ = nullptr;
    QTimer *liveTimer_ = nullptr;
    bool liveTheme_ = false;
    QList<Theme> themes_;
    int themeIndex_ = 0;
    QStringList recentProjects_;
};
