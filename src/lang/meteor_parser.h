#pragma once

#include <QVector>

#include "meteor_ast.h"
#include "meteor_lexer.h"

// Рекурсивный спуск: токены -> AST.
class MeteorParser {
public:
    explicit MeteorParser(QVector<Token> tokens);

    Program parse();

private:
    const Token &current() const;
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    Token advance();
    Token expect(TokenKind kind, const QString &message);

    Stmt parseStatement();
    Stmt parseCall(const Token &opening);
    Stmt parseInput(const Token &opening);
    Stmt parseAssignment(const Token &variable);
    Stmt parseIf(const Token &token);
    std::vector<Stmt> parseBlock();
    Expr parseValue();
    Expr parseRandom(const Token &opening);
    [[noreturn]] void error(const Token &token, const QString &message) const;

    QVector<Token> tokens_;
    int position_ = 0;
};
