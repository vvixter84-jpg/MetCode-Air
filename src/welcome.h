#pragma once

#include <QStringList>
#include <QWidget>

#include "theme.h"

class QLabel;
class QPushButton;
class QVBoxLayout;

class WelcomePage : public QWidget {
    Q_OBJECT
public:
    explicit WelcomePage(QWidget *parent = nullptr);

    void setRecentProjects(const QStringList &paths);
    void setTheme(const Theme &theme);

signals:
    void newFileRequested();
    void openFileRequested();
    void openFolderRequested();
    void newProjectRequested();
    void openRecentRequested(const QString &path);

private:
    void rebuildRecent();
    void refreshLanguageIcons();

    QVBoxLayout *recentLayout_ = nullptr;
    QLabel *recentEmpty_ = nullptr;
    QPushButton *meteorButton_ = nullptr;
    QPushButton *metscriptButton_ = nullptr;
    QStringList recentPaths_;
    Theme theme_;
};
