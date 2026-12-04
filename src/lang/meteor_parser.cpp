#include "meteor_parser.h"

#include <QRegularExpression>
#include <memory>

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
    if (match(TokenKind::SetBlock)) {
        Stmt stmt;
        stmt.kind = Stmt::Kind::SetBlock;
        stmt.pos = {token.line, token.column};
        stmt.thenBody = parseBlock();
        return stmt;
    }
    if (match(TokenKind::StartBlock)) {
        Stmt stmt;
        stmt.kind = Stmt::Kind::StartBlock;
        stmt.pos = {token.line, token.column};
        return stmt;
    }
    if (match(TokenKind::Clear)) {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Clear;
        stmt.pos = {token.line, token.column};
        return stmt;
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
        if (check(TokenKind::Identifier)
            && current().text.toLower() == "press") {
            error(current(), "[press] допустим только внутри -if-");
        }
        return parseInput(token);
    }
    if (match(TokenKind::Group)) {
        return parseGroupAssignment(token);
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
               "в скобках ожидалось text, draw, erase или random");
    const QString name = nameToken.text.toLower();
    expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");

    if (name == "text") {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Text;
        stmt.pos = {opening.line, opening.column};
        stmt.value = parseExpression();
        return stmt;
    }
    if (name == "draw") {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Draw;
        stmt.pos = {opening.line, opening.column};
        if (check(TokenKind::Coord)) {
            // Старый синтаксис (draw) 2y2x "X"; оставлен для совместимости.
            const Token coord = advance();
            stmt.hasCoord = true;
            stmt.x = coord.x;
            stmt.y = coord.y;
            if (match(TokenKind::Semicolon)) {
                stmt.value.kind = Expr::Kind::String;
                stmt.value.text = "*";
                stmt.value.pos = {opening.line, opening.column};
            } else {
                stmt.value = parseExpression();
                match(TokenKind::Semicolon);
            }
        } else {
            stmt.value = parseExpression();
            // Новый синтаксис: (draw) "3x 3y *".
            int x = 0;
            int y = 0;
            QString rest;
            if (parseCoordString(stmt.value, x, y, rest)) {
                stmt.hasCoord = true;
                stmt.x = x;
                stmt.y = y;
                stmt.value.kind = Expr::Kind::String;
                stmt.value.text = rest.isEmpty() ? "*" : rest;
                stmt.value.pos = {opening.line, opening.column};
            }
            match(TokenKind::Semicolon);
        }
        return stmt;
    }
    if (name == "erase") {
        Stmt stmt;
        stmt.kind = Stmt::Kind::Erase;
        stmt.pos = {opening.line, opening.column};
        const Expr value = parseExpression();
        int x = 0;
        int y = 0;
        QString rest;
        if (value.kind != Expr::Kind::String
            || !parseCoordString(value, x, y, rest) || !rest.isEmpty()) {
            error(nameToken,
                  "erase ожидает координату в виде \"3x 3y\"");
        }
        stmt.x = x;
        stmt.y = y;
        stmt.hasCoord = true;
        match(TokenKind::Semicolon);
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
    stmt.value = parseExpression();
    return stmt;
}

Stmt MeteorParser::parseGroupAssignment(const Token &group)
{
    expect(TokenKind::Assign, "после группы ожидалось '='");
    Stmt stmt;
    stmt.kind = Stmt::Kind::GroupAssign;
    stmt.pos = {group.line, group.column};
    stmt.name = group.text;

    // Значения группы разделяются пробелами и заканчиваются на новой строке.
    while (current().line == group.line
           && !check(TokenKind::End) && !check(TokenKind::EndOfFile)
           && !check(TokenKind::Start) && !check(TokenKind::RBrace)) {
        stmt.values.push_back(parseGroupValue());
    }
    if (stmt.values.empty()) {
        error(group, "группа должна содержать хотя бы одно значение");
    }
    return stmt;
}

Stmt MeteorParser::parseIf(const Token &token)
{
    expect(TokenKind::LParen, "после -if- ожидалось '('");
    Stmt stmt;
    stmt.kind = Stmt::Kind::If;
    stmt.pos = {token.line, token.column};

    if (check(TokenKind::LBracket)) {
        // -if- ([press] "w") { ... }
        advance();
        const Token press =
            expect(TokenKind::Identifier, "в скобках ожидалось [press]");
        if (press.text.toLower() != "press") {
            error(press, "в скобках ожидалось [press]");
        }
        expect(TokenKind::RBracket, "ожидалась закрывающая скобка ']'");
        stmt.isPress = true;
        stmt.pressKey = parseExpression();
        expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");
    } else {
        stmt.left = parseExpression();
        const Token op =
            expect(TokenKind::Compare, "ожидался оператор сравнения");
        stmt.right = parseExpression();
        stmt.op = op.text;
        expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");
    }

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
        if (check(TokenKind::EndOfFile) || check(TokenKind::End)) {
            error(current(), "блок не закрыт '}'");
        }
        body.push_back(parseStatement());
    }
    advance();
    return body;
}

Expr MeteorParser::parseValue()
{
    return parseExpression();
}

Expr MeteorParser::parseExpression()
{
    Expr expr = parseTerm();
    while (check(TokenKind::Plus) || check(TokenKind::Minus)) {
        const Token op = advance();
        Expr right = parseTerm();
        Expr binary;
        binary.kind = Expr::Kind::Binary;
        binary.op = op.text;
        binary.left = std::make_shared<Expr>(expr);
        binary.right = std::make_shared<Expr>(right);
        binary.pos = {op.line, op.column};
        expr = binary;
    }
    return expr;
}

Expr MeteorParser::parseTerm()
{
    Expr expr = parseFactor();
    while (check(TokenKind::Star) || check(TokenKind::Slash)) {
        const Token op = advance();
        Expr right = parseFactor();
        Expr binary;
        binary.kind = Expr::Kind::Binary;
        binary.op = op.text;
        binary.left = std::make_shared<Expr>(expr);
        binary.right = std::make_shared<Expr>(right);
        binary.pos = {op.line, op.column};
        expr = binary;
    }
    return expr;
}

Expr MeteorParser::parseFactor()
{
    if (match(TokenKind::Minus)) {
        const Token minus = tokens_[position_ - 1];
        Expr expr;
        expr.kind = Expr::Kind::Unary;
        expr.op = "-";
        expr.left = std::make_shared<Expr>(parseFactor());
        expr.pos = {minus.line, minus.column};
        return expr;
    }
    if (match(TokenKind::Plus)) {
        const Token plus = tokens_[position_ - 1];
        Expr expr;
        expr.kind = Expr::Kind::Unary;
        expr.op = "+";
        expr.left = std::make_shared<Expr>(parseFactor());
        expr.pos = {plus.line, plus.column};
        return expr;
    }
    return parsePrimary();
}

Expr MeteorParser::parsePrimary()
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
    if (match(TokenKind::Group)) {
        Expr expr;
        expr.kind = Expr::Kind::Group;
        expr.text = token.text;
        expr.pos = {token.line, token.column};
        if (!match(TokenKind::LBracket)) {
            error(token, QString("у группы ##%1 нужен индекс, например [0]")
                            .arg(token.text));
        }
        const Token index =
            expect(TokenKind::Number, "в индексе группы ожидалось число");
        expr.hasIndex = true;
        expr.index = index.number;
        expect(TokenKind::RBracket, "ожидалась закрывающая скобка ']'");
        return expr;
    }
    if (match(TokenKind::LParen)) {
        if (check(TokenKind::Identifier)
            && current().text.toLower() == "random") {
            return parseRandom(token);
        }
        Expr expr = parseExpression();
        expect(TokenKind::RParen, "ожидалась закрывающая скобка ')'");
        return expr;
    }
    error(token, "ожидалось значение: строка, число, #переменная, "
                 "##группа[n] или (random ...)");
}

Expr MeteorParser::parseGroupValue()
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
    if (match(TokenKind::Identifier)) {
        // В объявлении группы голое слово — это строковое значение.
        Expr expr;
        expr.kind = Expr::Kind::String;
        expr.text = token.text;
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
    error(token, "значения группы разделяются пробелами");
}

bool MeteorParser::parseCoordString(const Expr &expr, int &x, int &y,
                                    QString &rest) const
{
    if (expr.kind != Expr::Kind::String) {
        return false;
    }
    static const QRegularExpression coordRegex(
        "^\\s*(\\d+)\\s*x\\s*(\\d+)\\s*y(?:\\s+(.*))?\\s*$",
        QRegularExpression::CaseInsensitiveOption);
    const auto match = coordRegex.match(expr.text);
    if (!match.hasMatch()) {
        return false;
    }
    x = match.captured(1).toInt();
    y = match.captured(2).toInt();
    rest = match.captured(3).trimmed();
    return true;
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
