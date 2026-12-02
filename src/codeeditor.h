#pragma once

#include <QPlainTextEdit>
#include <QTextCharFormat>
#include <QVector>

#include "theme.h"

class QWidget;
class QSyntaxHighlighter;
class MeteorHighlighter;

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit CodeEditor(QWidget *parent = nullptr);

    void setTheme(const Theme &theme);
    void setLanguage(const QString &language);
    QString language() const { return language_; }

    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent *event);

signals:
    void cursorPositionInfo(int line, int column);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void updateLineNumberAreaWidth(int newBlockCount = 0);
    void updateLineNumberArea(const QRect &rect, int dy);
    void highlightCurrentLine();

    QWidget *lineNumberArea_ = nullptr;
    MeteorHighlighter *highlighter_ = nullptr;
    Theme theme_;
    QString language_ = "METEOR";
};
