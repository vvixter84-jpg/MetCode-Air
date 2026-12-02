#include "projecthub.h"

#include "logo.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QToolButton>
#include <QVBoxLayout>

#include <functional>
#include <algorithm>
#include <utility>

namespace {

class ClickableCard : public QFrame {
public:
    explicit ClickableCard(QWidget *parent = nullptr)
        : QFrame(parent)
    {
        setObjectName("Card");
        setAttribute(Qt::WA_Hover, true);
        setCursor(Qt::PointingHandCursor);
    }

    std::function<void()> onClick;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && onClick) {
            onClick();
        }
        QFrame::mousePressEvent(event);
    }
};

QWidget *makeLogo(const QString &path, int size)
{
    auto *label = new QLabel;
    label->setPixmap(logoPixmap(path, size, true));
    label->setFixedSize(size, size);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("background: transparent; border: none;");
    label->setProperty("logoPath", path);
    label->setProperty("logoSize", size);
    label->setAttribute(Qt::WA_TransparentForMouseEvents);
    return label;
}

QLabel *label(const QString &text, const char *object = nullptr, int size = 0)
{
    auto *l = new QLabel(text);
    if (object) {
        l->setObjectName(object);
    }
    if (size > 0) {
        QFont f = l->font();
        f.setPointSize(size);
        l->setFont(f);
    }
    l->setAttribute(Qt::WA_TransparentForMouseEvents);
    return l;
}

QFrame *languageCard(const QString &logo, const QString &title,
                     const QString &subtitle, const QString &badge,
                     bool available, QWidget *parent,
                     std::function<void()> action)
{
    auto *card = new ClickableCard(parent);
    card->setMinimumHeight(104);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    card->onClick = std::move(action);
    if (!available) {
        card->setCursor(Qt::ArrowCursor);
    }

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(18, 12, 16, 12);
    row->setSpacing(14);
    row->addWidget(makeLogo(logo, 52));
    auto *text = new QVBoxLayout;
    text->setSpacing(3);
    text->addWidget(label(title, "CardTitle"));
    text->addWidget(label(subtitle, "Muted", 8));
    auto *badgeLabel = label(badge, available ? "CardBadge" : "Dim", 7);
    text->addWidget(badgeLabel);
    row->addLayout(text, 1);
    auto *arrow = label(available ? "→" : "·", available ? "Arrow" : "Dim", 12);
    row->addWidget(arrow);
    return card;
}

} // namespace

ProjectHub::ProjectHub(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("Hub");
    setMinimumSize(980, 640);
    theme_ = Themes::all().front();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(38, 24, 38, 20);
    root->setSpacing(18);

    auto *header = new QHBoxLayout;
    header->setSpacing(10);
    header->addWidget(makeLogo(":/assets/app-mark.png", 28));
    auto *brandBox = new QVBoxLayout;
    brandBox->setSpacing(0);
    auto *brand = label("MetCode", "Wordmark");
    auto *tagline = label("code. easy.", "Muted", 8);
    brandBox->addWidget(brand);
    brandBox->addWidget(tagline);
    header->addLayout(brandBox);
    header->addStretch();
    themeButton_ = new QToolButton;
    themeButton_->setText("Тема");
    themeButton_->setPopupMode(QToolButton::InstantPopup);
    themeButton_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    header->addWidget(themeButton_);
    auto *version = label("0.2", "Dim", 8);
    header->addWidget(version);
    root->addLayout(header);

    auto *topRule = new QFrame;
    topRule->setObjectName("Hairline");
    topRule->setFixedHeight(1);
    root->addWidget(topRule);

    auto *intro = new QVBoxLayout;
    intro->setSpacing(4);
    auto *title = label("Проекты", "Title", 18);
    auto *subtitle = label(
        "Выбери приложение, открой папку или начни с чистого листа.",
        "Muted", 9);
    intro->addWidget(title);
    intro->addWidget(subtitle);
    root->addLayout(intro);

    auto *apps = new QHBoxLayout;
    apps->setSpacing(12);
    auto *meteor = languageCard(
        ":/assets/meteor-mark.png", "METEOR",
        "Консольные игры и сценарии на METEOR v2.0",
        "ДОСТУПНО", true, this, [this] {
            emit openFolderRequested();
        });
    auto *metscript = languageCard(
        ":/assets/metscript-mark.png", "MetScript",
        "HTML-транслятор · второе приложение языка",
        "СКОРО", false, this, [this] {
            QMessageBox::information(
                this, "MetScript",
                "MetScript появится в следующем обновлении MetCode.\n"
                "Место под второй язык уже зарезервировано.");
        });
    apps->addWidget(meteor, 1);
    apps->addWidget(metscript, 1);
    root->addLayout(apps);

    auto *recentHeader = new QHBoxLayout;
    auto *recentTitle = label("Недавние", "Section");
    recentHeader->addWidget(recentTitle);
    recentHeader->addStretch();
    auto *newProject = new QPushButton("＋  Новый проект");
    newProject->setObjectName("Accent");
    connect(newProject, &QPushButton::clicked, this, &ProjectHub::newProjectRequested);
    auto *openFolder = new QPushButton("Открыть папку");
    openFolder->setObjectName("Ghost");
    connect(openFolder, &QPushButton::clicked, this, &ProjectHub::openFolderRequested);
    recentHeader->addWidget(openFolder);
    recentHeader->addWidget(newProject);
    root->addLayout(recentHeader);

    auto *recentHost = new QWidget;
    recentHost->setObjectName("HubRecent");
    auto *recentHostLayout = new QVBoxLayout(recentHost);
    recentHostLayout->setContentsMargins(0, 6, 0, 0);
    recentHostLayout->setSpacing(8);

    recentGrid_ = new QGridLayout;
    recentGrid_->setSpacing(8);
    recentGrid_->setAlignment(Qt::AlignTop);
    recentHostLayout->addLayout(recentGrid_);

    emptyRecent_ = label(
        "Пока нет недавних проектов. Создай первый — это займёт пару секунд.",
        "Dim", 9);
    emptyRecent_->setAlignment(Qt::AlignCenter);
    emptyRecent_->setMinimumHeight(88);
    recentHostLayout->addStretch(1);
    recentHostLayout->addWidget(emptyRecent_);
    recentHostLayout->addStretch(1);
    root->addWidget(recentHost, 1);

    auto *footer = new QHBoxLayout;
    footer->addWidget(label("MetCode 0.2 · C++ / Qt", "Dim", 8));
    footer->addStretch();
    footer->addWidget(label("METEOR  ·  METSCRIPT", "Dim", 8));
    root->addLayout(footer);
}

void ProjectHub::setTheme(const Theme &theme)
{
    theme_ = theme;
    refreshLogos();
    update();
}

void ProjectHub::refreshLogos()
{
    const auto logos = findChildren<QLabel *>();
    for (QLabel *logo : logos) {
        const QString path = logo->property("logoPath").toString();
        if (path.isEmpty()) {
            continue;
        }
        const int size = logo->property("logoSize").toInt();
        if (size > 0) {
            logo->setPixmap(logoPixmap(path, size, theme_.dark));
        }
    }
}

void ProjectHub::setRecentProjects(const QStringList &paths)
{
    recentPaths_ = paths;
    rebuildRecent();
}

void ProjectHub::rebuildRecent()
{
    while (QLayoutItem *item = recentGrid_->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
    emptyRecent_->setVisible(recentPaths_.isEmpty());
    int row = 0;
    int col = 0;
    for (const QString &path : recentPaths_) {
        QWidget *card = makeRecentCard(path);
        recentGrid_->addWidget(card, row, col);
        ++col;
        if (col == 2) {
            col = 0;
            ++row;
        }
    }
    refreshLogos();
}

QWidget *ProjectHub::makeRecentCard(const QString &path)
{
    QFileInfo info(path);
    auto *card = new ClickableCard;
    card->setMinimumHeight(60);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    card->onClick = [this, path] {
        if (QFileInfo(path).isDir()) {
            emit openProject(path);
        }
    };

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(12, 8, 12, 8);
    row->setSpacing(10);
    row->addWidget(makeLogo(":/assets/app-mark.png", 24));
    auto *text = new QVBoxLayout;
    text->setSpacing(1);
    text->addWidget(label(info.fileName(), "ProjectName", 9));
    QString display = QDir::toNativeSeparators(info.absoluteFilePath());
    QFontMetrics fm(font());
    display = fm.elidedText(display, Qt::ElideMiddle, 360);
    auto *pathLabel = label(display, "Muted", 8);
    pathLabel->setToolTip(info.absoluteFilePath());
    text->addWidget(pathLabel);
    row->addLayout(text, 1);
    auto *date = label(info.lastModified().toString("dd.MM.yyyy"), "Dim", 8);
    row->addWidget(date);
    return card;
}

void ProjectHub::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);
    p.fillRect(rect(), theme_.bg);

    QRadialGradient glow(QPointF(width() * 0.92, height() * 1.05),
                         width() * 0.78);
    glow.setColorAt(0.0, QColor(40, 220, 110, 16));
    glow.setColorAt(0.5, QColor(12, 70, 38, 5));
    glow.setColorAt(1.0, QColor(theme_.bg.red(), theme_.bg.green(),
                                theme_.bg.blue(), 0));
    p.fillRect(rect(), glow);
}
