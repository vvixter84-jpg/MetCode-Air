#include "meteor_parser.h"

MeteorParser::MeteorParser(QVector<Token> tokens)
    : tokens_(std::move(tokens))
{
}

const Token &MeteorParser::current() const
{
    return tokens_[position_];
}

bool MeteorParser::check(TokenKind kind) const
{
    return current().kind == kind;
}

bool MeteorParser::match(TokenKind kind)
{
    if (!check(kind)) {
        return false;
    }
    advance();
    return true;
}

Token MeteorParser::advance()
{
    const Token token = current();
    if (token.kind != TokenKind::EndOfFile) {
        ++position_;
    }
    return token;
}

Token MeteorParser::expect(TokenKind kind, const QString &message)
{
    if (!check(kind)) {
        error(current(), message);
    }
    return advance();
}

Program MeteorParser::parse()
{
    expect(TokenKind::Start, "программа должна начинаться с //start");
    Program program;
    while (!check(TokenKind::End)) {
        if (check(TokenKind::EndOfFile)) {
            error(current(), "программа не завершена //end");
        }
        program.statements.push_back(parseStatement());
    }
    advance(); // //end
    if (!check(TokenKind::EndOfFile)) {
        error(current(), "после //end не должно быть кода");
    }
    return program;
}

Stmt MeteorParser::parseStatement()
{
    const Token token = current();
    if (match(TokenKind::If)) {
        return parseIf(token);
    }
    if (match(TokenKind::Console)) {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Console;
        stmt.pos = {token.line, token.column};
        return stmt;
    }
    if (match(TokenKind::Window)) {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Window;
        stmt.pos = {token.line, token.column};
        stmt.number = token.number;  // ширина
        stmt.number2 = token.amount; // высота
        return stmt;
    }
    if (match(TokenKind::Move)) {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Move;
        stmt.pos = {token.line, token.column};
        stmt.number = token.amount;
        stmt.direction = token.direction;
        return stmt;
    }
    if (match(TokenKind::LParen)) {
        return parseCall(token);
    }
    if (match(TokenKind::LBracket)) {
        return parseInput(token);
    }
    if (match(TokenKind::Variable)) {
        return parseAssignment(token);
    }
    if (check(TokenKind::Else)) {
        error(token, "-else- допустим только после -if-");
    }
    error(token, "ожидалась инструкция");
}

Stmt MeteorParser::parseCall(const Token &opening)
{
    const Token nameToken =
        expect(TokenKind::Identifier,
               "в скобках ожидалось text, draw или random");
    const QString name = nameToken.text.toLower();
    expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");

    if (name == "text") {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Text;
        stmt.pos = {opening.line, opening.column};
        stmt.value = parseValue();
        return stmt;
    }
    if (name == "draw") {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Draw;
        stmt.pos = {opening.line, opening.column};
        if (check(TokenKind::Coord)) {
            const Token coord = advance();
            stmt.hasCoord = true;
            stmt.x = coord.x;
            stmt.y = coord.y;
            if (match(TokenKind::Semicolon)) {
                stmt.value.kind = Expr::Kind::String;
                stmt.value.text = "*";
                stmt.value.pos = {opening.line, opening.column};
            } else {
                stmt.value = parseValue();
                match(TokenKind::Semicolon);
            }
        } else {
            stmt.value = parseValue();
        }
        return stmt;
    }
    if (name == "random") {
        error(nameToken, "random используется только как значение");
    }
    error(nameToken, QString("неизвестная команда (%1)").arg(nameToken.text));
}

Stmt MeteorParser::parseInput(const Token &opening)
{
    const Token keyword =
        expect(TokenKind::Identifier, "ожидалась конструкция [input]");
    if (keyword.text.toLower() != "input") {
        error(keyword, "ожидалась конструкция [input]");
    }
    expect(TokenKind::RBracket, "ожидалась закрывающая скобка ']'");
    expect(TokenKind::Arrow, "после [input] ожидалось '->'");
    const Token variable =
        expect(TokenKind::Variable, "после '->' ожидалась переменная (#имя)");
    Stmt stmt;
    stmt.kind = Stmt::Kind::Input;
    stmt.pos = {opening.line, opening.column};
    stmt.name = variable.text;
    return stmt;
}

Stmt MeteorParser::parseAssignment(const Token &variable)
{
    expect(TokenKind::Assign, "после переменной ожидалось '='");
    Stmt stmt;
    stmt.kind = Stmt::Kind::Assign;
    stmt.pos = {variable.line, variable.column};
    stmt.name = variable.text;
    stmt.value = parseValue();
    return stmt;
}

Stmt MeteorParser::parseIf(const Token &token)
{
    expect(TokenKind::LParen, "после -if- ожидалось '('");
    Expr left = parseValue();
    const Token op =
        expect(TokenKind::Compare, "ожидался оператор сравнения");
    Expr right = parseValue();
    expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");

    Stmt stmt;
    stmt.kind = Stmt::Kind::If;
    stmt.pos = {token.line, token.column};
    stmt.left = left;
    stmt.right = right;
    stmt.op = op.text;
    stmt.thenBody = parseBlock();
    if (match(TokenKind::Else)) {
        stmt.hasElse = true;
        stmt.elseBody = parseBlock();
    }
    return stmt;
}

std::vector<Stmt> MeteorParser::parseBlock()
{
    expect(TokenKind::LBrace, "ожидалась открывающая скобка '{'");
    std::vector<Stmt> body;
    while (!check(TokenKind::RBrace)) {
        if (check(TokenKind::EndOfFile)) {
            error(current(), "блок не закрыт '}'");
        }
        body.push_back(parseStatement());
    }
    advance();
    return body;
}

Expr MeteorParser::parseValue()
{
    const Token token = current();
    if (match(TokenKind::String)) {
        Expr expr;
        expr.kind = Expr::Kind::String;
        expr.text = token.text;
        expr.pos = {token.line, token.column};
        return expr;
    }
    if (match(TokenKind::Number)) {
        Expr expr;
        expr.kind = Expr::Kind::Integer;
        expr.number = token.number;
        expr.pos = {token.line, token.column};
        return expr;
    }
    if (match(TokenKind::Variable)) {
        Expr expr;
        expr.kind = Expr::Kind::Variable;
        expr.text = token.text;
        expr.pos = {token.line, token.column};
        return expr;
    }
    if (match(TokenKind::LParen)) {
        return parseRandom(token);
    }
    error(token, "ожидалось значение: строка, число, #переменная или (random ...)");
}

Expr MeteorParser::parseRandom(const Token &opening)
{
    const Token name =
        expect(TokenKind::Identifier, "после '(' ожидалось random");
    if (name.text.toLower() != "random") {
        error(name, "после '(' ожидалось random");
    }
    if (match(TokenKind::RParen)) {
        Expr expr;
        expr.kind = Expr::Kind::Random;
        expr.low = 0;
        expr.high = 100;
        expr.pos = {opening.line, opening.column};
        return expr;
    }
    const Token low =
        expect(TokenKind::Number, "ожидалось начало диапазона");
    expect(TokenKind::Minus, "в диапазоне ожидался '-'");
    const Token high =
        expect(TokenKind::Number, "ожидался конец диапазона");
    expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");
    if (low.number > high.number) {
        error(name, QString("неверный диапазон random %1-%2: "
                            "начало больше конца")
                       .arg(low.number).arg(high.number));
    }
    Expr expr;
    expr.kind = Expr::Kind::Random;
    expr.low = low.number;
    expr.high = high.number;
    expr.pos = {opening.line, opening.column};
    return expr;
}

void MeteorParser::error(const Token &token, const QString &message) const
{
    throw MeteorError(MeteorErrorKind::Parser, message,
                      token.line, token.column);
}
