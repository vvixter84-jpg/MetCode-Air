#include "welcome.h"

#include "logo.h"

#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QLabel *makeLabel(const QString &text, const char *object = nullptr)
{
    auto *label = new QLabel(text);
    if (object) {
        label->setObjectName(object);
    }
    return label;
}

QPushButton *makeAction(const QString &glyph, const QString &text)
{
    auto *button = new QPushButton(QString("%1   %2").arg(glyph, text));
    button->setObjectName("WelcomeAction");
    button->setCursor(Qt::PointingHandCursor);
    button->setFlat(true);
    button->setMinimumHeight(27);
    return button;
}

QFrame *walkthrough(const QString &title, const QString &description,
                    bool updated = false)
{
    auto *card = new QFrame;
    card->setObjectName("WelcomeCard");
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(12, 9, 12, 9);
    layout->setSpacing(10);
    auto *glyph = makeLabel("▸", "Accent");
    glyph->setFixedWidth(14);
    layout->addWidget(glyph);
    auto *text = new QVBoxLayout;
    text->setSpacing(2);
    auto *heading = new QHBoxLayout;
    heading->setSpacing(7);
    heading->addWidget(makeLabel(title, "WelcomeCardTitle"));
    if (updated) {
        heading->addWidget(makeLabel("NEW", "CardBadge"));
    }
    heading->addStretch();
    text->addLayout(heading);
    text->addWidget(makeLabel(description, "Muted"));
    layout->addLayout(text, 1);
    return card;
}

QPushButton *languageButton(const QString &path, const QString &title,
                            const QString &subtitle)
{
    auto *button = new QPushButton(QString("%1   ·   %2").arg(title, subtitle));
    button->setObjectName("WelcomeAction");
    button->setCursor(Qt::PointingHandCursor);
    button->setFlat(true);
    button->setIconSize(QSize(28, 28));
    button->setMinimumHeight(36);
    button->setProperty("logoPath", path);
    button->setProperty("logoSize", 28);
    button->setIcon(QIcon(logoPixmap(path, 28, true)));
    return button;
}

} // namespace

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("Welcome");
    theme_ = Themes::all().front();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(54, 42, 54, 32);
    root->setSpacing(0);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(64);

    auto *left = new QVBoxLayout;
    left->setSpacing(6);
    left->addWidget(makeLabel("MetCode Air", "WelcomeTitle"));
    left->addWidget(makeLabel("code. easy.", "WelcomeSubtitle"));
    left->addSpacing(24);
    left->addWidget(makeLabel("Start", "WelcomeSection"));
    left->addSpacing(4);

    auto *newFile = makeAction("＋", "New File...");
    auto *openFile = makeAction("⌕", "Open File...");
    auto *openFolder = makeAction("▱", "Open Folder...");
    auto *newProject = makeAction("＋", "New Project...");
    left->addWidget(newFile);
    left->addWidget(openFile);
    left->addWidget(openFolder);
    left->addWidget(newProject);

    left->addSpacing(18);
    left->addWidget(makeLabel("Languages", "WelcomeSection"));
    left->addSpacing(2);
    meteorButton_ = languageButton(
        ":/assets/meteor-mark.png", "METEOR", "консольные игры");
    metscriptButton_ = languageButton(
        ":/assets/metscript-mark.png", "MetScript", "HTML · скоро");
    left->addWidget(meteorButton_);
    left->addWidget(metscriptButton_);
    connect(meteorButton_, &QPushButton::clicked, this,
            &WelcomePage::openFolderRequested);
    connect(metscriptButton_, &QPushButton::clicked, this, [this] {
        QMessageBox::information(
            this, "MetScript",
            "MetScript появится в следующем обновлении MetCode.\n"
            "Место под второй язык уже зарезервировано.");
    });

    left->addSpacing(18);
    left->addWidget(makeLabel("Recent", "WelcomeSection"));
    left->addSpacing(4);
    recentLayout_ = new QVBoxLayout;
    recentLayout_->setSpacing(2);
    left->addLayout(recentLayout_);
    recentEmpty_ = makeLabel("Нет недавних проектов", "Dim");
    recentEmpty_->setContentsMargins(0, 4, 0, 0);
    left->addWidget(recentEmpty_);
    left->addStretch(1);

    auto *right = new QVBoxLayout;
    right->setSpacing(6);
    right->addWidget(makeLabel("Walkthroughs", "WelcomeSection"));
    right->addSpacing(4);
    right->addWidget(walkthrough(
        "Get started with MetCode",
        "Открой папку проекта и запусти первую программу METEOR."));
    right->addWidget(walkthrough(
        "Learn the fundamentals",
        "Переменные, условия, ввод и вывод — в одном проекте."));
    right->addWidget(walkthrough(
        "Draw on the canvas",
        "Холст, координаты и рисование символами.", true));
    right->addSpacing(20);
    right->addWidget(makeLabel("Announcements", "WelcomeSection"));
    right->addSpacing(4);
    right->addWidget(makeLabel(
        "MetCode Air 3.1 · METEOR 2.4",
        "ProjectName"));
    right->addWidget(makeLabel(
        "Математика, группы, макросы, [press], //clear и новые координаты X/Y.",
        "Muted"));
    right->addSpacing(8);
    right->addWidget(makeLabel(
        "Новый интерфейс в духе VSCodium: меню, панели и вкладки.",
        "Muted"));
    right->addStretch(1);

    columns->addLayout(left, 1);
    columns->addLayout(right, 1);
    root->addLayout(columns, 1);

    connect(newFile, &QPushButton::clicked, this, &WelcomePage::newFileRequested);
    connect(openFile, &QPushButton::clicked, this, &WelcomePage::openFileRequested);
    connect(openFolder, &QPushButton::clicked, this,
            &WelcomePage::openFolderRequested);
    connect(newProject, &QPushButton::clicked, this,
            &WelcomePage::newProjectRequested);
}

void WelcomePage::setRecentProjects(const QStringList &paths)
{
    recentPaths_ = paths;
    rebuildRecent();
}

void WelcomePage::setTheme(const Theme &theme)
{
    theme_ = theme;
    refreshLanguageIcons();
}

void WelcomePage::refreshLanguageIcons()
{
    for (QPushButton *button : {meteorButton_, metscriptButton_}) {
        if (!button) {
            continue;
        }
        const QString path = button->property("logoPath").toString();
        const int size = button->property("logoSize").toInt();
        if (!path.isEmpty() && size > 0) {
            button->setIcon(QIcon(logoPixmap(path, size, theme_.dark)));
        }
    }
}

void WelcomePage::rebuildRecent()
{
    while (QLayoutItem *item = recentLayout_->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
    recentEmpty_->setVisible(recentPaths_.isEmpty());
    int count = 0;
    for (const QString &path : recentPaths_) {
        if (count++ >= 6) {
            break;
        }
        QFileInfo info(path);
        auto *button = new QPushButton(info.fileName());
        button->setObjectName("WelcomeRecent");
        button->setCursor(Qt::PointingHandCursor);
        button->setFlat(true);
        button->setToolTip(QDir::toNativeSeparators(info.absoluteFilePath()));
        button->setMinimumHeight(24);
        connect(button, &QPushButton::clicked, this,
                [this, path] { emit openRecentRequested(path); });
        recentLayout_->addWidget(button);
    }
}
