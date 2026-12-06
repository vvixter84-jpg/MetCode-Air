#pragma once

#include <QHash>
#include <QStringList>
#include <QWidget>

#include "theme.h"

class QFileSystemModel;
class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QTabWidget;
class QTextBrowser;
class QToolButton;
class QTreeView;
class QSplitter;
class QWidget;
class CodeEditor;
class MeteorRunner;
class SnowOverlay;
class WelcomePage;
class TimersWidget;
class TimeWeatherWidget;
class AsciiPetWidget;

class CanvasView : public QWidget {
public:
    explicit CanvasView(QWidget *parent = nullptr);

    void setTheme(const Theme &theme);
    void setCanvas(const QStringList &rows, int width, int height);
    void clear();

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    Theme theme_;
    QStringList rows_;
    int width_ = 0;
    int height_ = 0;
    qreal zoom_ = 1.0;
};

class Workspace : public QWidget {
    Q_OBJECT
public:
    explicit Workspace(QWidget *parent = nullptr);

    void setTheme(const Theme &theme);
    void openProject(const QString &path);
    void setRecentProjects(const QStringList &paths);
    void showWelcome();
    void showDocumentation();
    void openFileDialog();
    QString projectPath() const { return projectPath_; }
    bool hasProject() const { return !projectPath_.isEmpty(); }
    QToolButton *themeButton() const { return themeButton_; }
    bool saveCurrent();
    bool saveAll();
    bool hasUnsavedDocuments() const;
    void runProject() { runCurrent(); }
    void stopProject() { stopRun(); }
    void newFile() { createNewFile(); }
    void togglePanel();
    void showPanel(bool visible);
    void showExplorer();
    void goToLineDialog();
    void focusSearch();
    void searchProject(const QString &text);
    void clearTerminal();
    void toggleAirPanel();
    void setGithubUrl(const QString &url) { githubUrl_ = url; }

signals:
    void backRequested();
    void projectTitleChanged(const QString &title);
    void openFolderRequested();
    void newProjectRequested();
    void openRecentRequested(const QString &path);
    void themeRequested();

protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void buildLegacyUi();
    QWidget *makeTerminalPage();
    QWidget *makeExplorerPage();
    QWidget *makeSearchPage();
    QWidget *makePlaceholderPage();
    void ensureWelcome();
    void closeAllEditors();
    void runSearch(const QString &query);
    void showSidebarPage(int page);
    void setActiveActivity(QToolButton *button);
    void createNewFile();
    void openFile(const QString &path);
    CodeEditor *currentEditor() const;
    CodeEditor *editorForPath(const QString &path) const;
    void addEditorTab(const QString &path, const QString &text);
    void closeTab(int index);
    void updateTabTitle(CodeEditor *editor);
    bool saveEditor(CodeEditor *editor, bool saveAs = false);
    void updateCursorInfo();
    void updateStatusFile();
    void applyEditorTheme(CodeEditor *editor);
    void runCurrent();
    void stopRun();
    void setRunningState(bool running);
    void appendTerminal(const QString &text,
                        const QColor &color = QColor());
    void showInput();
    void submitInput();
    void finishRun(const QString &status, double elapsed);
    void openProblem(const QString &message, int line, int column);
    void gotoLine(int line, int column);
    void refreshTree();

    Theme theme_;
    QString projectPath_;
    QString projectName_;
    QString language_ = "METEOR";

    QWidget *sidebar_ = nullptr;
    QStackedWidget *sideStack_ = nullptr;
    QWidget *explorerPage_ = nullptr;
    QWidget *searchPage_ = nullptr;
    QWidget *placeholderPage_ = nullptr;
    QWidget *explorerEmpty_ = nullptr;
    QLabel *explorerProject_ = nullptr;
    QLineEdit *searchInput_ = nullptr;
    QListWidget *searchResults_ = nullptr;
    QToolButton *activityExplorer_ = nullptr;
    QToolButton *activitySearch_ = nullptr;
    QToolButton *activityRun_ = nullptr;
    QToolButton *activityLogo_ = nullptr;
    QFrame *airPanel_ = nullptr;
    QTreeView *airTree_ = nullptr;
    QLabel *airProject_ = nullptr;
    TimersWidget *timersWidget_ = nullptr;
    TimeWeatherWidget *weatherWidget_ = nullptr;
    AsciiPetWidget *petWidget_ = nullptr;
    QString githubUrl_ = "https://github.com/";
    QWidget *panel_ = nullptr;
    QFileSystemModel *fileModel_ = nullptr;
    QTreeView *tree_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QTabWidget *bottomTabs_ = nullptr;
    WelcomePage *welcome_ = nullptr;
    int welcomeIndex_ = -1;
    QTextBrowser *documentation_ = nullptr;
    int documentationIndex_ = -1;
    QPlainTextEdit *terminal_ = nullptr;
    QLineEdit *input_ = nullptr;
    QWidget *inputRow_ = nullptr;
    QPushButton *sendButton_ = nullptr;
    QListWidget *problems_ = nullptr;
    CanvasView *canvas_ = nullptr;
    QToolButton *runButton_ = nullptr;
    QToolButton *stopButton_ = nullptr;
    QToolButton *themeButton_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *fileLabel_ = nullptr;
    QLabel *cursorLabel_ = nullptr;
    QLabel *languageLabel_ = nullptr;
    QLabel *projectLabel_ = nullptr;
    QLabel *topLogo_ = nullptr;
    QLabel *terminalState_ = nullptr;
    MeteorRunner *runner_ = nullptr;
    SnowOverlay *snow_ = nullptr;

    bool running_ = false;
    bool canvasReady_ = false;
    bool terminalPlaceholder_ = false;
    QString currentRunPath_;
    QString runSource_;
    bool runStale_ = false;
    int runTabIndex_ = -1;
};
