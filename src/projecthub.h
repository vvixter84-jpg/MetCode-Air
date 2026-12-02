#pragma once

#include <QStringList>
#include <QWidget>

#include "theme.h"

class QVBoxLayout;
class QGridLayout;
class QLabel;
class QToolButton;

class ProjectHub : public QWidget {
    Q_OBJECT
public:
    explicit ProjectHub(QWidget *parent = nullptr);

    void setTheme(const Theme &theme);
    void setRecentProjects(const QStringList &paths);
    QToolButton *themeButton() const { return themeButton_; }

signals:
    void openProject(const QString &path);
    void newProjectRequested();
    void openFolderRequested();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void rebuildRecent();
    void refreshLogos();
    QWidget *makeRecentCard(const QString &path);

    Theme theme_;
    QStringList recentPaths_;
    QToolButton *themeButton_ = nullptr;
    QGridLayout *recentGrid_ = nullptr;
    QLabel *emptyRecent_ = nullptr;
};
