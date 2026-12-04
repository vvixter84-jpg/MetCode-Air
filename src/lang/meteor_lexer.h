#pragma once

#include <QString>
#include <QVector>

#include "meteor_ast.h"

enum class TokenKind {
    Start,
    End,
    Console,
    Clear,
    Window,
    If,
    Else,
    SetBlock,
    StartBlock,
    String,
    Number,
    Variable,
    Group,
    Identifier,
    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Assign,
    Arrow,
    Compare,
    Plus,
    Minus,
    Star,
    Slash,
    Move,
    Coord,
    Semicolon,
    EndOfFile
};

struct Token {
    TokenKind kind = TokenKind::EndOfFile;
    QString text;
    int number = 0;
    int x = 0;
    int y = 0;
    int amount = 0;
    QString direction;
    int line = 1;
    int column = 1;
};

// Лексер переводит текст METEOR в поток токенов.
// Все сообщения об ошибках содержат строку и столбец.
class MeteorLexer {
public:
    explicit MeteorLexer(QString source);

    QVector<Token> tokenize();

private:
    void skipWhitespace();
    void skipAtComment();
    void readCommentOrDirective();
    void readString();
    void readVariable();
    void readGroup();
    void readNumber();
    bool readCoord();
    bool readKeyword();
    bool readMove();
    bool readIdentifier();
    void appendToken(TokenKind kind, const QString &text = QString());
    [[noreturn]] void error(const QString &message, int line, int column) const;

    QString source_;
    int index_ = 0;
    int line_ = 1;
    int column_ = 1;
    int lineStart_ = 0;
    QVector<Token> tokens_;
};
