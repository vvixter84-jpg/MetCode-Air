#include "theme.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QSettings>
#include <QStringList>

namespace Themes {

// Загружает пользовательские темы из themes.ini рядом с EXE.
// Формат: [my-theme] с ключами name, dark, bg, panel, surface,
// text, muted, accent, accentSoft, string.
static QList<Theme> loadCustomThemes()
{
    QList<Theme> result;
    const QString path =
        QCoreApplication::applicationDirPath() + "/themes.ini";
    if (!QFileInfo::exists(path)) {
        return result;
    }
    QSettings settings(path, QSettings::IniFormat);
    for (const QString &group : settings.childGroups()) {
        settings.beginGroup(group);
        const bool dark = settings.value("dark", true).toBool();
        const QString name = settings.value("name", group).toString();
        const QString bg = settings.value("bg", dark ? "#060806" : "#f5f5f5").toString();
        const QString panel = settings.value("panel", dark ? "#0c0f0c" : "#ececec").toString();
        const QString surface = settings.value("surface", dark ? "#111511" : "#ffffff").toString();
        const QString text = settings.value("text", dark ? "#eef7ee" : "#151815").toString();
        const QString muted = settings.value("muted", dark ? "#879487" : "#6c746c").toString();
        const QString accent = settings.value("accent", "#57f287").toString();
        const QString accentSoft = settings.value("accentSoft", "#2fbd67").toString();
        const QString stringColor = settings.value("string", dark ? "#b7e6bd" : "#28704d").toString();
        const QString accentLight = settings.value("accentLight", "").toString();
        const QString accentDark = settings.value("accentDark", "").toString();

        Theme theme = makeDark(group, name, bg, panel, surface, text, muted,
                               accent, accentSoft, stringColor);
        theme.dark = dark;
        theme.id = group;
        theme.name = name;
        if (!dark) {
            // Для светлой пользовательской темы берём Paper как основу
            // и аккуратно заменяем основные цвета.
            theme = makePaper();
            theme.id = group;
            theme.name = name;
            theme.dark = false;
            theme.bg = QColor(bg);
            theme.panel = QColor(panel);
            theme.surface = QColor(surface);
            theme.text = QColor(text);
            theme.muted = QColor(muted);
            theme.border = mix(panel.isEmpty() ? QColor("#d5cebd") : QColor(panel),
                               QColor(text), 0.16);
            theme.accent = QColor(accent);
            theme.accentHover = QColor(accentSoft);
            theme.onAccent = QColor("#ffffff");
            theme.synString = QColor(stringColor);
            theme.accentLight = mix(theme.accent, QColor("#ffffff"), 0.38);
            theme.accentDark = mix(theme.accent, theme.bg, 0.42);
        }
        if (!accentLight.isEmpty()) {
            theme.accentLight = QColor(accentLight);
        }
        if (!accentDark.isEmpty()) {
            theme.accentDark = QColor(accentDark);
        }
        result.append(theme);
        settings.endGroup();
    }
    return result;
}

QColor mix(const QColor &a, const QColor &b, qreal t)
{
    t = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(
        a.redF() * (1.0 - t) + b.redF() * t,
        a.greenF() * (1.0 - t) + b.greenF() * t,
        a.blueF() * (1.0 - t) + b.blueF() * t);
}

Theme makeDark(const QString &id, const QString &name,
               const QString &bg, const QString &panel,
               const QString &surface, const QString &text,
               const QString &muted, const QString &accent,
               const QString &accentSoft, const QString &stringColor)
{
    Theme t;
    t.id = id;
    t.name = name;
    t.dark = true;
    t.bg = QColor(bg);
    t.panel = QColor(panel);
    t.surface = QColor(surface);
    t.surfaceAlt = mix(t.surface, t.bg, 0.25);
    t.hover = mix(t.surface, t.accent = QColor(accent), 0.14);
    t.border = mix(t.panel, t.accent, 0.11);
    t.text = QColor(text);
    t.muted = QColor(muted);
    t.dim = mix(t.muted, t.bg, 0.45);
    t.accent = QColor(accent);
    t.accentHover = QColor(accentSoft);
    t.accentLight = mix(t.accent, QColor("#ffffff"), 0.38);
    t.accentDark = mix(t.accent, t.bg, 0.42);
    t.accentAlt = t.accent;
    t.onAccent = QColor("#04120a");
    t.selection = mix(t.surface, t.accent, 0.24);
    t.editor = t.surface;
    t.gutter = t.bg;
    t.canvas = t.bg;
    t.grid = mix(t.bg, t.accent, 0.15);
    t.success = t.accent;
    t.warning = QColor("#e8c36a");
    t.error = QColor("#ff6f61");

    t.synDirective = t.accent;
    t.synComment = mix(t.muted, t.bg, 0.25);
    t.synKeyword = mix(t.accent, QColor("#ffffff"), 0.22);
    t.synBuiltin = t.accentHover;
    t.synString = QColor(stringColor);
    t.synVariable = mix(t.text, t.accent, 0.24);
    t.synNumber = t.accentHover;
    t.synOperator = mix(t.text, t.accent, 0.15);
    t.synMove = mix(t.accent, t.text, 0.30);
    t.synBracket = t.dim;
    return t;
}

Theme makePaper()
{
    Theme t;
    t.id = "paper";
    t.name = "Paper";
    t.dark = false;
    t.bg = QColor("#f2efe6");
    t.panel = QColor("#e8e3d6");
    t.surface = QColor("#fbf9f2");
    t.surfaceAlt = QColor("#ffffff");
    t.hover = QColor("#eef7ef");
    t.border = QColor("#d5cebd");
    t.text = QColor("#1b211a");
    t.muted = QColor("#6d746b");
    t.dim = QColor("#9a9f95");
    t.accent = QColor("#0b9b58");
    t.accentHover = QColor("#087c46");
    t.accentLight = QColor("#8bffb9");
    t.accentDark = QColor("#076b3d");
    t.onAccent = QColor("#ffffff");
    t.selection = QColor("#cbe7d4");
    t.editor = t.surface;
    t.gutter = t.bg;
    t.canvas = QColor("#ebe7dc");
    t.grid = QColor("#d5cfbf");
    t.success = t.accent;
    t.warning = QColor("#a46b00");
    t.error = QColor("#c0392b");
    t.synDirective = t.accent;
    t.synComment = QColor("#8b9187");
    t.synKeyword = QColor("#b34425");
    t.synBuiltin = QColor("#267a55");
    t.synString = QColor("#267a55");
    t.synVariable = QColor("#7b4f00");
    t.synNumber = QColor("#a44900");
    t.synOperator = QColor("#4d5b4f");
    t.synMove = QColor("#8c3d68");
    t.synBracket = QColor("#7a8178");
    return t;
}

Theme makeMono()
{
    Theme t;
    t.id = "mono";
    t.name = "Black / White";
    t.dark = true;
    t.bg = QColor("#000000");
    t.panel = QColor("#080808");
    t.surface = QColor("#0d0d0d");
    t.surfaceAlt = QColor("#161616");
    t.hover = QColor("#1b1b1b");
    t.border = QColor("#2a2a2a");
    t.text = QColor("#ffffff");
    t.muted = QColor("#a6a6a6");
    t.dim = QColor("#6d6d6d");
    t.accent = QColor("#ffffff");
    t.accentHover = QColor("#dedede");
    t.accentLight = QColor("#ffffff");
    t.accentDark = QColor("#ffffff");
    t.onAccent = QColor("#000000");
    t.selection = QColor("#303030");
    t.editor = QColor("#050505");
    t.gutter = QColor("#000000");
    t.canvas = QColor("#000000");
    t.grid = QColor("#1f1f1f");
    t.success = QColor("#ffffff");
    t.warning = QColor("#c7c7c7");
    t.error = QColor("#ffffff");
    t.synDirective = QColor("#ffffff");
    t.synComment = QColor("#707070");
    t.synKeyword = QColor("#f2f2f2");
    t.synBuiltin = QColor("#d0d0d0");
    t.synString = QColor("#bdbdbd");
    t.synVariable = QColor("#e4e4e4");
    t.synNumber = QColor("#ffffff");
    t.synOperator = QColor("#a0a0a0");
    t.synMove = QColor("#cfcfcf");
    t.synBracket = QColor("#888888");
    return t;
}

Theme makeInverse()
{
    Theme t;
    t.id = "inverse";
    t.name = "White / Black";
    t.dark = false;
    t.bg = QColor("#ffffff");
    t.panel = QColor("#f3f3f3");
    t.surface = QColor("#ffffff");
    t.surfaceAlt = QColor("#ececec");
    t.hover = QColor("#e4e4e4");
    t.border = QColor("#cfcfcf");
    t.text = QColor("#000000");
    t.muted = QColor("#555555");
    t.dim = QColor("#8a8a8a");
    t.accent = QColor("#000000");
    t.accentHover = QColor("#242424");
    t.accentLight = QColor("#000000");
    t.accentDark = QColor("#000000");
    t.onAccent = QColor("#ffffff");
    t.selection = QColor("#d6d6d6");
    t.editor = QColor("#ffffff");
    t.gutter = QColor("#f7f7f7");
    t.canvas = QColor("#ffffff");
    t.grid = QColor("#dedede");
    t.success = QColor("#000000");
    t.warning = QColor("#555555");
    t.error = QColor("#000000");
    t.synDirective = QColor("#000000");
    t.synComment = QColor("#898989");
    t.synKeyword = QColor("#000000");
    t.synBuiltin = QColor("#303030");
    t.synString = QColor("#505050");
    t.synVariable = QColor("#1e1e1e");
    t.synNumber = QColor("#000000");
    t.synOperator = QColor("#5a5a5a");
    t.synMove = QColor("#333333");
    t.synBracket = QColor("#777777");
    return t;
}

Theme makeNewYear()
{
    // Тёмная еловая тема с белым снегом и красно-зелёными акцентами.
    Theme t = makeDark("newyear", "New Year",
                       "#05100a", "#081a11", "#0c2417",
                       "#f3fff7", "#8fb8a0", "#39d47a", "#1eaa5d",
                       "#b9ffd0");
    t.live = true;
    t.accentAlt = QColor("#ff4f63");
    t.accentHover = QColor("#58eb95");
    t.accentLight = mix(t.accent, QColor("#ffffff"), 0.42);
    t.accentDark = mix(t.accent, t.bg, 0.46);
    t.selection = mix(t.surface, t.accent, 0.28);
    t.grid = mix(t.bg, t.accent, 0.19);
    t.error = QColor("#ff6574");
    t.warning = QColor("#ffd166");
    t.synDirective = QColor("#ff6b7a");
    t.synKeyword = QColor("#ff6b7a");
    t.synBuiltin = QColor("#6cff9f");
    t.synString = QColor("#b9ffd0");
    t.synVariable = QColor("#8fc9ff");
    t.synNumber = QColor("#ff9a7a");
    t.synOperator = QColor("#ffd166");
    t.synMove = QColor("#ffd166");
    return t;
}

QList<Theme> all()
{
    QList<Theme> themes = {
        makeNewYear(),
        makeDark("carbon", "Carbon", "#040705", "#080c09", "#0d120f",
                 "#e8f3ea", "#7f9084", "#37e27a", "#1c9e56", "#9ed7a4"),
        makeDark("matrix", "Matrix", "#000400", "#020902", "#051005",
                 "#d6ffe0", "#5f9d6f", "#00ff66", "#00b34a", "#8cffab"),
        makeDark("emerald", "Emerald", "#04100b", "#061810", "#0a2218",
                 "#e4f7ee", "#7eaa94", "#1cc98a", "#0e8a5a", "#97e1b5"),
        makeDark("mint", "Mint", "#061311", "#081b18", "#0c2521",
                 "#e9fffb", "#83b6af", "#67f0c8", "#26a98d", "#a7f0dc"),
        makeDark("forest", "Forest", "#0a0e07", "#11180c", "#172112",
                 "#eef4e6", "#9aac88", "#b3e05b", "#7a9f36", "#cfe79a"),
        makeDark("lime", "Lime", "#0d0f03", "#161a05", "#1e240a",
                 "#f6fadf", "#a8b077", "#d7ff3f", "#91b300", "#e8f8a8"),
        makeDark("ocean", "Ocean", "#031014", "#061a20", "#0a242c",
                 "#e6fbff", "#7faab3", "#3de3e0", "#169c9c", "#a6f2ee"),
        makeDark("glacier", "Glacier", "#070d14", "#0a1622", "#102131",
                 "#edf7ff", "#8ba9c2", "#62bcff", "#2b7fbd", "#b8ddff"),
        makeDark("violet", "Violet", "#0c0714", "#130d1f", "#1a122b",
                 "#f4efff", "#a294ba", "#b88bff", "#7b50c9", "#dbc8ff"),
        makeDark("magenta", "Magenta", "#120611", "#1c0a1a", "#271026",
                 "#ffeefb", "#c08bae", "#ff63cf", "#c02a93", "#ffb7e8"),
        makeDark("crimson", "Crimson", "#120606", "#1c0a0a", "#281010",
                 "#fff0f0", "#c18f8f", "#ff6666", "#c23434", "#ffb8b8"),
        makeDark("ember", "Ember", "#120b05", "#1d1108", "#29170c",
                 "#fff4e8", "#c2a186", "#ff914d", "#c45c1e", "#ffcfa8"),
        makeDark("gold", "Gold", "#100d04", "#191406", "#241d0a",
                 "#fff9e8", "#bfb080", "#f5c842", "#ae8614", "#ffe9a3"),
        makeDark("graphite", "Graphite", "#080808", "#0f0f0f", "#161616",
                 "#e8e8e8", "#8a8a8a", "#cfcfcf", "#8f8f8f", "#b8b8b8"),
        makeMono(),
        makeInverse(),
        makePaper(),
    };
    themes += loadCustomThemes();
    return themes;
}

QString styleSheet(const Theme &t)
{
    QString qss = R"QSS(
* { outline: none; }
QWidget {
    color: @TEXT@;
    font-family: "Segoe UI";
    font-size: 9pt;
}
QWidget#Root, QWidget#Workspace, QWidget#Hub, QDialog {
    background: @BG@;
}
QWidget#Welcome {
    background: @SURFACE@;
}
QTextBrowser#Documentation {
    background: @SURFACE@;
    color: @TEXT@;
    border: none;
    padding: 22px 28px;
    selection-background-color: @SELECTION@;
}
QWidget#TitleBar {
    background: @BG@;
}
QMenuBar {
    background: @BG@;
    color: @TEXT@;
    border: none;
    padding: 0;
}
QMenuBar::item {
    background: transparent;
    padding: 3px 7px;
    border-radius: 3px;
}
QMenuBar::item:selected {
    background: @HOVER@;
    color: @TEXT@;
}
QLineEdit#CommandSearch {
    background: @PANEL@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    border-radius: 4px;
    padding: 2px 8px;
    font-size: 8pt;
}
QLineEdit#CommandSearch:focus {
    border-color: @MUTED@;
}
QToolButton#ActivityLogo {
    background: transparent;
    border: none;
    padding: 0;
    border-radius: 4px;
}
QToolButton#ActivityLogo:hover {
    background: @HOVER@;
}
QToolButton#TopIcon {
    color: @ACCENT@;
    background: transparent;
    border: none;
    border-radius: 4px;
    padding: 2px 6px;
    font-size: 11pt;
}
QToolButton#TopIcon:hover {
    background: @HOVER@;
}
QFrame#ActivityBar {
    background: @PANEL@;
    border-right: 1px solid @BORDER@;
}
QFrame#AirPanel {
    background: @PANEL@;
    border-left: 1px solid @BORDER@;
}
QWidget#AirCard {
    background: @SURFACE@;
    border: none;
    border-radius: 6px;
}
QLabel#AirSection {
    color: @ACCENT@;
    font-size: 7pt;
    font-weight: 700;
}
QLabel#AirTitle {
    color: @TEXT@;
    font-size: 8pt;
    font-weight: 700;
}
QLabel#AirMuted {
    color: @MUTED@;
    font-size: 8pt;
}
QLabel#AirTime {
    color: @TEXT@;
    font-size: 19pt;
    font-weight: 600;
}
QLabel#TimerTime {
    color: @ACCENT@;
    font-family: "Cascadia Code", "Consolas";
    font-size: 11pt;
    font-weight: 600;
}
QLabel#PetAscii {
    color: @ACCENT@;
    font-family: "Cascadia Code", "Consolas";
    font-size: 9pt;
}
QToolButton#AirMini {
    color: @MUTED@;
    background: transparent;
    border: none;
    border-radius: 3px;
    padding: 0;
    font-size: 11pt;
}
QToolButton#AirMini:hover {
    color: @TEXT@;
    background: @HOVER@;
}
QTreeView#AirTree {
    background: transparent;
    border: none;
    color: @TEXT@;
}
QToolButton#Activity {
    background: transparent;
    border: none;
    border-radius: 4px;
    padding: 0;
}
QToolButton#Activity:hover {
    background: @HOVER@;
}
QFrame#StatusBar {
    background: @STATUS_GRADIENT@;
    border: none;
}
QLabel#StatusText {
    color: @ONACCENT@;
    font-size: 8pt;
}
QToolButton#StatusButton {
    color: @ONACCENT@;
    background: transparent;
    border: none;
    padding: 0 3px;
    font-size: 8pt;
}
QToolButton#StatusButton:hover {
    background: transparent;
    color: @ONACCENT@;
}
QLabel#WelcomeTitle {
    font-size: 26pt;
    font-weight: 600;
}
QLabel#WelcomeSubtitle {
    color: @MUTED@;
    font-size: 11pt;
}
QLabel#WelcomeSection {
    font-size: 11pt;
    font-weight: 600;
}
QPushButton#WelcomeAction {
    background: transparent;
    border: none;
    text-align: left;
    color: @TEXT@;
    padding: 3px 0;
    font-size: 9.5pt;
}
QPushButton#WelcomeAction:hover {
    color: @ACCENT@;
}
QPushButton#WelcomeRecent {
    background: transparent;
    border: none;
    text-align: left;
    color: @ACCENT@;
    padding: 2px 0;
    font-size: 9pt;
}
QPushButton#WelcomeRecent:hover {
    color: @TEXT@;
}
QFrame#WelcomeCard {
    background: @PANEL@;
    border: none;
    border-radius: 5px;
}
QLabel#WelcomeCardTitle {
    font-size: 9.5pt;
    font-weight: 600;
}
QFrame#Panel, QFrame#Sidebar {
    background: @BG@;
    border: none;
}
QFrame#Surface, QWidget#Surface {
    background: @SURFACE@;
    border: none;
}
QWidget#HubRecent {
    background: transparent;
    border: none;
}
QFrame#TopBar {
    background: @BG@;
    border: none;
}
QFrame#Hairline {
    background: @BORDER@;
    border: none;
}
QFrame#Card {
    background: @PANEL@;
    border: none;
    border-radius: 10px;
}
QFrame#Card:hover {
    background: @SURFACE@;
}
QLabel {
    background: transparent;
}
QLabel#Muted, QLabel[muted="true"] {
    color: @MUTED@;
}
QLabel#Dim {
    color: @DIM@;
}
QLabel#Accent {
    color: @ACCENT@;
}
QLabel#Title {
    font-size: 18pt;
    font-weight: 600;
}
QLabel#Wordmark {
    font-size: 13pt;
    font-weight: 700;
}
QLabel#CardTitle {
    font-size: 11pt;
    font-weight: 600;
}
QLabel#ProjectName {
    font-size: 9pt;
    font-weight: 600;
}
QLabel#CardBadge {
    color: @BADGE@;
    font-size: 7pt;
    font-weight: 700;
}
QLabel#Arrow {
    color: @MUTED@;
    font-size: 12pt;
}
QLabel#Section {
    color: @MUTED@;
    font-size: 7pt;
    font-weight: 700;
}
QPushButton {
    background: @SURFACEALT@;
    color: @TEXT@;
    border: none;
    border-radius: 6px;
    padding: 6px 12px;
}
QPushButton:hover {
    background: @HOVER@;
}
QPushButton:pressed {
    background: @SURFACE@;
}
QPushButton:disabled {
    color: @DIM@;
    background: @SURFACE@;
}
QPushButton#Accent {
    background: @ACCENT_GRADIENT@;
    color: @ONACCENT@;
    border: none;
    font-weight: 700;
}
QPushButton#Accent:hover {
    background: @ACCENTHOVER@;
}
QPushButton#Ghost {
    background: transparent;
    border: none;
    color: @MUTED@;
    padding: 6px 8px;
}
QPushButton#Ghost:hover {
    background: @HOVER@;
    color: @TEXT@;
}
QPushButton#Danger {
    background: transparent;
    border: 1px solid @ERROR@;
    color: @ERROR@;
}
QPushButton#Danger:hover {
    background: @ERROR@;
    color: @ONACCENT@;
}
QToolButton {
    background: transparent;
    border: none;
    border-radius: 5px;
    padding: 4px 7px;
    color: @MUTED@;
}
QToolButton:hover {
    background: @HOVER@;
    color: @TEXT@;
}
QToolButton#Accent {
    background: @ACCENT_GRADIENT@;
    color: @ONACCENT@;
    font-weight: 600;
    padding: 6px 12px;
    border-radius: 6px;
}
QToolButton#Accent:hover {
    background: @ACCENTHOVER@;
}
QLineEdit {
    background: @BG@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    border-radius: 5px;
    padding: 5px 8px;
    selection-background-color: @SELECTION@;
}
QLineEdit:focus {
    border-color: @ACCENT@;
}
QPlainTextEdit, QTextEdit {
    background: @SURFACE@;
    color: @TEXT@;
    border: none;
    selection-background-color: @SELECTION@;
}
QPlainTextEdit#Terminal {
    background: @BG@;
    color: @TEXT@;
    font-family: "Cascadia Code", "Consolas";
    font-size: 9pt;
}
QTreeView {
    background: transparent;
    color: @TEXT@;
    border: none;
    padding: 2px;
    selection-background-color: @SELECTION@;
    alternate-background-color: transparent;
}
QTreeView::item {
    padding: 3px 2px;
    border: none;
}
QTreeView::item:hover {
    background: @HOVER@;
}
QTreeView::item:selected {
    background: @SELECTION@;
    color: @TEXT@;
}
QTreeView::branch {
    background: transparent;
}
QHeaderView::section {
    background: transparent;
    color: @MUTED@;
    border: none;
    padding: 4px;
}
QTabWidget::pane {
    border: none;
    background: @SURFACE@;
}
QTabWidget::tab-bar {
    left: 0;
}
QTabBar::tab {
    background: transparent;
    color: @MUTED@;
    border: none;
    border-bottom: 1px solid transparent;
    padding: 6px 10px;
    margin-right: 0;
}
QTabBar::tab:hover {
    color: @TEXT@;
}
QTabBar::tab:selected {
    color: @TEXT@;
    background: transparent;
    border-bottom: 1px solid @ACCENT@;
}
QTabBar::close-button {
    image: url(:/assets/close.png);
    subcontrol-position: right;
    margin-left: 6px;
}
QTabBar::close-button:hover {
    image: url(:/assets/close-hover.png);
}
QMenu {
    background: @SURFACE@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    padding: 5px;
}
QMenu::item {
    padding: 6px 26px 6px 22px;
    border-radius: 4px;
}
QMenu::item:selected {
    background: @HOVER@;
    color: @TEXT@;
}
QMenu::separator {
    height: 1px;
    background: @BORDER@;
    margin: 4px 8px;
}
QScrollBar:vertical {
    background: transparent;
    width: 6px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: @SURFACEALT@;
    min-height: 24px;
    border-radius: 3px;
}
QScrollBar::handle:vertical:hover {
    background: @MUTED@;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
    height: 0;
}
QScrollBar:horizontal {
    background: transparent;
    height: 6px;
    margin: 0;
}
QScrollBar::handle:horizontal {
    background: @SURFACEALT@;
    min-width: 24px;
    border-radius: 3px;
}
QScrollBar::handle:horizontal:hover {
    background: @MUTED@;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
    background: transparent;
    width: 0;
}
QSplitter::handle {
    background: @BORDER@;
}
QSplitter::handle:hover {
    background: @ACCENT@;
}
QListWidget {
    background: @SURFACE@;
    border: none;
    color: @TEXT@;
}
QListWidget::item {
    padding: 6px 8px;
    border-bottom: 1px solid @BORDER@;
}
QListWidget::item:selected {
    background: @SELECTION@;
}
QToolTip {
    background: @SURFACE@;
    color: @TEXT@;
    border: 1px solid @BORDER@;
    padding: 4px;
}
)QSS";

    const QList<QPair<QString, QColor>> values = {
        {"@BG@", t.bg}, {"@PANEL@", t.panel}, {"@SURFACE@", t.surface},
        {"@SURFACEALT@", t.surfaceAlt}, {"@HOVER@", t.hover},
        {"@BORDER@", t.border}, {"@TEXT@", t.text}, {"@MUTED@", t.muted},
        {"@DIM@", t.dim}, {"@ACCENT@", t.accent},
        {"@ACCENTALT@", t.accentAlt},
        {"@BADGE@", t.live ? t.accentAlt : t.accent},
        {"@ACCENTHOVER@", t.accentHover}, {"@ONACCENT@", t.onAccent},
        {"@SELECTION@", t.selection}, {"@ERROR@", t.error},
    };
    for (const auto &[token, color] : values) {
        qss.replace(token, color.name(QColor::HexRgb));
    }
    const QString accentGradient = QString(
        "qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 %1, stop:1 %2)")
        .arg(t.accentLight.name(QColor::HexRgb),
             t.accentDark.name(QColor::HexRgb));
    qss.replace("@ACCENT_GRADIENT@", accentGradient);

    // В новогодней теме полоса статуса переходит от зелёного к красному.
    QString statusGradient = accentGradient;
    if (t.live) {
        statusGradient = QString(
            "qlineargradient(x1:0, y1:0, x2:1, y2:0, "
            "stop:0 %1, stop:0.55 %2, stop:1 %3)")
            .arg(t.accentLight.name(QColor::HexRgb),
                 t.accent.name(QColor::HexRgb),
                 t.accentAlt.name(QColor::HexRgb));
    }
    qss.replace("@STATUS_GRADIENT@", statusGradient);
    return qss;
}

} // namespace Themes
