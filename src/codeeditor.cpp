#include "codeeditor.h"

#include <QFontDatabase>
#include <QKeyEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSyntaxHighlighter>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFormat>

#include <algorithm>

namespace {

class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(CodeEditor *editor)
        : QWidget(editor), editor_(editor)
    {
        setObjectName("LineNumbers");
    }

    QSize sizeHint() const override
    {
        return QSize(editor_->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        editor_->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor *editor_;
};

QString monospaceFamily()
{
    const QStringList preferred = {
        "Cascadia Code", "Cascadia Mono", "JetBrains Mono",
        "Fira Code", "Consolas", "DejaVu Sans Mono"
    };
    const QStringList families = QFontDatabase::families();
    for (const QString &name : preferred) {
        if (families.contains(name)) {
            return name;
        }
    }
    return "Consolas";
}

} // namespace

class MeteorHighlighter : public QSyntaxHighlighter {
public:
    MeteorHighlighter(QTextDocument *document, const Theme &theme)
        : QSyntaxHighlighter(document), theme_(theme)
    {
        pattern_ = QRegularExpression(
            R"((?<string>"(?:\\.|[^"\\\n])*")|(?<directive>//[ \t]*(?:start|end|console|clear|window)\b[^\n]*)|(?<comment>//[^\n]*|@[^\n]*)|(?<keyword>-if-|-else-|-setblock-|-startblock-)|(?<builtin>(?<=\()(?:text|draw|erase|random)\b|(?<=\[)(?:input|press)(?=\]))|(?<move>\+\d+(?:up|down|left|right)\b)|(?<group>##[^\W\d]\w*)|(?<variable>#[^\W\d]\w*)|(?<number>\b\d+\b)|(?<operator>==|!=|>=|<=|->|[><=+\-*/])|(?<paren>[()])|(?<bracket>[\[\]])|(?<brace>[{}]))",
            QRegularExpression::CaseInsensitiveOption);
        buildFormats();
    }

    void setTheme(const Theme &theme)
    {
        theme_ = theme;
        buildFormats();
        rehighlight();
    }

    void highlightBlock(const QString &text) override
    {
        auto it = pattern_.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            for (const QString &name : names_) {
                if (match.capturedStart(name) >= 0) {
                    setFormat(match.capturedStart(name),
                              match.capturedLength(name), formats_.value(name));
                    break;
                }
            }
        }
    }

private:
    void make(const QString &name, const QColor &color, bool bold = false,
              bool italic = false)
    {
        QTextCharFormat format;
        format.setForeground(color);
        if (bold) {
            format.setFontWeight(QFont::DemiBold);
        }
        if (italic) {
            format.setFontItalic(true);
        }
        formats_.insert(name, format);
    }

    void buildFormats()
    {
        formats_.clear();
        // Цвета новых элементов METEOR 2.4. В тёмной и светлой теме
        // используем разные оттенки, чтобы сохранить контраст.
        const QColor paren = theme_.dark ? QColor("#c792ea")
                                         : QColor("#8e44ad");
        const QColor bracket = theme_.dark ? QColor("#7bd88f")
                                           : QColor("#1e8449");
        const QColor variable = theme_.dark ? QColor("#6cb6ff")
                                            : QColor("#1f6feb");
        const QColor comment = theme_.dark ? QColor("#ff6b6b")
                                           : QColor("#c0392b");
        const QColor operatorColor = theme_.dark ? QColor("#f2cc60")
                                                 : QColor("#8a6d00");

        make("directive", comment, true);
        make("comment", comment, false, true);
        make("keyword", theme_.synKeyword, true);
        make("builtin", theme_.synBuiltin, true);
        make("string", theme_.synString);
        make("group", variable, true);
        make("variable", variable);
        make("number", theme_.synNumber);
        make("operator", operatorColor);
        make("move", operatorColor);
        make("paren", paren, true);
        make("bracket", bracket, true);
        make("brace", theme_.synBracket);
    }

    Theme theme_;
    QRegularExpression pattern_;
    QHash<QString, QTextCharFormat> formats_;
    const QStringList names_ = {
        "string", "directive", "comment", "keyword", "builtin",
        "move", "group", "variable", "number", "operator",
        "paren", "bracket", "brace"
    };
};

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
{
    theme_ = Themes::all().front();
    setObjectName("Editor");
    setFrameShape(QFrame::NoFrame);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4.0);
    setFont(QFont(monospaceFamily(), 11));
    lineNumberArea_ = new LineNumberArea(this);
    highlighter_ = new MeteorHighlighter(document(), theme_);

    connect(this, &QPlainTextEdit::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged,
            this, &CodeEditor::highlightCurrentLine);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this] {
        emit cursorPositionInfo(textCursor().blockNumber() + 1,
                                textCursor().positionInBlock() + 1);
    });
    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
    setTheme(theme_);
}

void CodeEditor::setTheme(const Theme &theme)
{
    theme_ = theme;
    QPalette pal = palette();
    pal.setColor(QPalette::Base, theme.editor);
    pal.setColor(QPalette::Text, theme.text);
    pal.setColor(QPalette::Highlight, theme.selection);
    pal.setColor(QPalette::HighlightedText, theme.text);
    setPalette(pal);
    setStyleSheet(QString(
        "QPlainTextEdit { background: %1; color: %2; border: none; "
        "selection-background-color: %3; }")
        .arg(theme.editor.name(), theme.text.name(),
             theme.selection.name()));
    lineNumberArea_->update();
    highlighter_->setTheme(theme);
    highlightCurrentLine();
}

void CodeEditor::setLanguage(const QString &language)
{
    language_ = language;
    highlighter_->rehighlight();
}

int CodeEditor::lineNumberAreaWidth() const
{
    int digits = 1;
    int max = std::max(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }
    return std::max(42, 12 + fontMetrics().horizontalAdvance('9') * digits);
}

void CodeEditor::updateLineNumberAreaWidth(int)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy != 0) {
        lineNumberArea_->scroll(0, dy);
    } else {
        lineNumberArea_->update(0, rect.y(), lineNumberArea_->width(),
                                rect.height());
    }
    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    const QRect cr = contentsRect();
    lineNumberArea_->setGeometry(QRect(cr.left(), cr.top(),
                                       lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Tab) {
        textCursor().insertText("    ");
        return;
    }
    if (event->key() == Qt::Key_Return
        || event->key() == Qt::Key_Enter) {
        QTextCursor cursor = textCursor();
        const QString blockText = cursor.block().text();
        const int pos = cursor.positionInBlock();
        QString indent;
        for (QChar ch : blockText.left(pos)) {
            if (ch == ' ' || ch == '\t') {
                indent += ch;
            } else {
                break;
            }
        }
        if (blockText.left(pos).trimmed().endsWith('{')) {
            indent += "    ";
        }
        cursor.beginEditBlock();
        cursor.insertText("\n" + indent);
        cursor.endEditBlock();
        setTextCursor(cursor);
        return;
    }
    QPlainTextEdit::keyPressEvent(event);
}

void CodeEditor::highlightCurrentLine()
{
    QList<QTextEdit::ExtraSelection> selections;
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        QColor lineColor = Themes::mix(theme_.editor, theme_.accent, 0.055);
        selection.format.setBackground(lineColor);
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        selections.append(selection);
    }
    setExtraSelections(selections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(lineNumberArea_);
    painter.fillRect(event->rect(), theme_.gutter);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block)
                         .translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    QFont numberFont(monospaceFamily(), 9);

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const QString number = QString::number(blockNumber + 1);
            const bool current = blockNumber == textCursor().blockNumber();
            painter.setFont(numberFont);
            painter.setPen(current ? theme_.accent : theme_.dim);
            painter.drawText(0, top, lineNumberArea_->width() - 9,
                             fontMetrics().height(), Qt::AlignRight, number);
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}
