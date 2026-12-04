#include "meteor_lexer.h"

#include <QRegularExpression>

namespace {

bool isIdentStart(QChar c)
{
    return c == '_' || c.isLetter();
}

bool isIdentPart(QChar c)
{
    return c == '_' || c.isLetterOrNumber();
}

bool isDigit(QChar c)
{
    return c.isDigit();
}

} // namespace

MeteorLexer::MeteorLexer(QString source)
    : source_(std::move(source))
{
    // UTF-8 BOM не должен попадать в первый токен.
    if (source_.startsWith(QChar(0xFEFF))) {
        source_.remove(0, 1);
    }
}

QVector<Token> MeteorLexer::tokenize()
{
    index_ = 0;
    line_ = 1;
    column_ = 1;
    lineStart_ = 0;
    tokens_.clear();

    while (true) {
        skipWhitespace();
        if (index_ >= source_.size()) {
            break;
        }
        if (source_.mid(index_, 2) == "//") {
            readCommentOrDirective();
            continue;
        }
        if (source_[index_] == '@') {
            skipAtComment();
            continue;
        }

        const QChar c = source_[index_];
        if (c == '"') {
            readString();
        } else if (source_.mid(index_, 2) == "##") {
            readGroup();
        } else if (c == '#') {
            readVariable();
        } else if (c == '(') {
            appendToken(TokenKind::LParen, "(");
            ++index_;
            ++column_;
        } else if (c == ')') {
            appendToken(TokenKind::RParen, ")");
            ++index_;
            ++column_;
        } else if (c == '{') {
            appendToken(TokenKind::LBrace, "{");
            ++index_;
            ++column_;
        } else if (c == '}') {
            appendToken(TokenKind::RBrace, "}");
            ++index_;
            ++column_;
        } else if (c == '[') {
            appendToken(TokenKind::LBracket, "[");
            ++index_;
            ++column_;
        } else if (c == ']') {
            appendToken(TokenKind::RBracket, "]");
            ++index_;
            ++column_;
        } else if (c == ';') {
            appendToken(TokenKind::Semicolon, ";");
            ++index_;
            ++column_;
        } else if (readCoord()) {
            continue;
        } else if (isDigit(c)) {
            readNumber();
        } else if (readKeyword()) {
            continue;
        } else if (readMove()) {
            continue;
        } else if (source_.mid(index_, 2) == "->") {
            appendToken(TokenKind::Arrow, "->");
            index_ += 2;
            column_ += 2;
        } else if (source_.mid(index_, 2) == "=="
                   || source_.mid(index_, 2) == "!="
                   || source_.mid(index_, 2) == ">="
                   || source_.mid(index_, 2) == "<=") {
            appendToken(TokenKind::Compare, source_.mid(index_, 2));
            index_ += 2;
            column_ += 2;
        } else if (c == '>' || c == '<') {
            appendToken(TokenKind::Compare, QString(c));
            ++index_;
            ++column_;
        } else if (c == '=') {
            appendToken(TokenKind::Assign, "=");
            ++index_;
            ++column_;
        } else if (c == '+') {
            appendToken(TokenKind::Plus, "+");
            ++index_;
            ++column_;
        } else if (c == '*') {
            appendToken(TokenKind::Star, "*");
            ++index_;
            ++column_;
        } else if (c == '/') {
            appendToken(TokenKind::Slash, "/");
            ++index_;
            ++column_;
        } else if (c == '-') {
            appendToken(TokenKind::Minus, "-");
            ++index_;
            ++column_;
        } else if (readIdentifier()) {
            continue;
        } else {
            error(QString("неизвестный символ %1").arg(c), line_, column_);
        }
    }

    appendToken(TokenKind::EndOfFile);
    return tokens_;
}

void MeteorLexer::skipWhitespace()
{
    while (index_ < source_.size()) {
        const QChar c = source_[index_];
        if (c == ' ' || c == '\t' || c == '\r') {
            ++index_;
            ++column_;
        } else if (c == '\n') {
            ++index_;
            ++line_;
            column_ = 1;
            lineStart_ = index_;
        } else {
            break;
        }
    }
}

void MeteorLexer::skipAtComment()
{
    // @ — комментарий до конца строки. Внутри строк он остаётся обычным
    // символом, потому что строки разбираются раньше.
    int lineEnd = source_.indexOf('\n', index_);
    if (lineEnd < 0) {
        lineEnd = source_.size();
    }
    column_ += lineEnd - index_;
    index_ = lineEnd;
}

void MeteorLexer::readCommentOrDirective()
{
    int lineEnd = source_.indexOf('\n', index_);
    if (lineEnd < 0) {
        lineEnd = source_.size();
    }
    QString fragment = source_.mid(index_, lineEnd - index_);
    if (fragment.endsWith('\r')) {
        fragment.chop(1);
    }
    const bool atLineStart =
        source_.mid(lineStart_, index_ - lineStart_).trimmed().isEmpty();

    if (atLineStart) {
        const QString content = fragment.mid(2).trimmed();
        const QString lower = content.toLower();
        if (lower == "start") {
            appendToken(TokenKind::Start);
        } else if (lower == "end") {
            appendToken(TokenKind::End);
        } else if (lower == "console") {
            appendToken(TokenKind::Console);
        } else if (lower == "clear") {
            appendToken(TokenKind::Clear);
        } else {
            static const QRegularExpression windowRegex(
                "^window\\s*:\\s*(\\d+)\\s*[xх]\\s*(\\d+)$",
                QRegularExpression::CaseInsensitiveOption);
            const auto windowMatch = windowRegex.match(content);
            if (windowMatch.hasMatch()) {
                Token token;
                token.kind = TokenKind::Window;
                token.number = windowMatch.captured(1).toInt();  // width
                token.amount = windowMatch.captured(2).toInt();  // height
                token.line = line_;
                token.column = column_;
                tokens_.append(token);
            } else {
                static const QRegularExpression wordRegex(
                    "^([A-Za-zА-Яа-яЁё_]+)");
                const auto wordMatch = wordRegex.match(content);
                if (wordMatch.hasMatch()) {
                    const QString word = wordMatch.captured(1).toLower();
                    if (word == "start" || word == "end"
                        || word == "console" || word == "window"
                        || word == "clear") {
                        error("неверный синтаксис директивы", line_, column_);
                    }
                }
                // Обычный комментарий — просто пропускаем.
            }
        }
    }

    column_ += fragment.size();
    index_ = lineEnd;
}

void MeteorLexer::readString()
{
    const int startLine = line_;
    const int startColumn = column_;
    ++index_;
    ++column_;
    QString value;

    while (index_ < source_.size()) {
        const QChar c = source_[index_];
        if (c == '"') {
            ++index_;
            ++column_;
            Token token;
            token.kind = TokenKind::String;
            token.text = value;
            token.line = startLine;
            token.column = startColumn;
            tokens_.append(token);
            return;
        }
        if (c == '\r' || c == '\n') {
            error("незакрытая строковая константа", startLine, startColumn);
        }
        if (c == '\\') {
            if (index_ + 1 >= source_.size()) {
                error("незавершённая escape-последовательность",
                      startLine, startColumn);
            }
            const QChar next = source_[index_ + 1];
            if (next == '"') {
                value += '"';
            } else if (next == '\\') {
                value += '\\';
            } else if (next == 'n') {
                value += '\n';
            } else if (next == 'r') {
                value += '\r';
            } else if (next == 't') {
                value += '\t';
            } else {
                error(QString("неизвестная escape-последовательность \\%1")
                          .arg(next),
                      line_, column_);
            }
            index_ += 2;
            column_ += 2;
            continue;
        }
        value += c;
        ++index_;
        ++column_;
    }

    error("незакрытая строковая константа", startLine, startColumn);
}

void MeteorLexer::readVariable()
{
    const int start = index_;
    ++index_;
    ++column_;
    if (index_ >= source_.size() || !isIdentStart(source_[index_])) {
        error("после '#' ожидается имя переменной", line_, column_);
    }
    const int nameStart = index_;
    while (index_ < source_.size() && isIdentPart(source_[index_])) {
        ++index_;
        ++column_;
    }
    Token token;
    token.kind = TokenKind::Variable;
    token.text = source_.mid(nameStart, index_ - nameStart);
    token.line = line_;
    token.column = column_ - token.text.size();
    tokens_.append(token);
    Q_UNUSED(start)
}

void MeteorLexer::readGroup()
{
    // ##name — группа значений. Одиночный # остаётся обычной переменной.
    ++index_;
    ++index_;
    column_ += 2;
    if (index_ >= source_.size() || !isIdentStart(source_[index_])) {
        error("после '##' ожидается имя группы", line_, column_);
    }
    const int nameStart = index_;
    while (index_ < source_.size() && isIdentPart(source_[index_])) {
        ++index_;
        ++column_;
    }
    Token token;
    token.kind = TokenKind::Group;
    token.text = source_.mid(nameStart, index_ - nameStart);
    token.line = line_;
    token.column = column_ - token.text.size();
    tokens_.append(token);
}

void MeteorLexer::readNumber()
{
    const int start = index_;
    while (index_ < source_.size() && isDigit(source_[index_])) {
        ++index_;
        ++column_;
    }
    Token token;
    token.kind = TokenKind::Number;
    token.text = source_.mid(start, index_ - start);
    token.number = token.text.toInt();
    token.line = line_;
    token.column = column_ - token.text.size();
    tokens_.append(token);
}

bool MeteorLexer::readCoord()
{
    static const QRegularExpression coordRegex(
        "(\\d+)\\s*y\\s*(\\d+)\\s*x\\b",
        QRegularExpression::CaseInsensitiveOption);
    const auto match = coordRegex.match(source_, index_);
    if (!match.hasMatch() || match.capturedStart() != index_) {
        return false;
    }
    Token token;
    token.kind = TokenKind::Coord;
    token.y = match.captured(1).toInt();
    token.x = match.captured(2).toInt();
    token.line = line_;
    token.column = column_;
    tokens_.append(token);
    const int length = match.capturedLength();
    index_ += length;
    column_ += length;
    return true;
}

bool MeteorLexer::readKeyword()
{
    const QString four = source_.mid(index_, 4).toLower();
    if (four == "-if-") {
        appendToken(TokenKind::If, source_.mid(index_, 4));
        index_ += 4;
        column_ += 4;
        return true;
    }
    const QString six = source_.mid(index_, 6).toLower();
    if (six == "-else-") {
        appendToken(TokenKind::Else, source_.mid(index_, 6));
        index_ += 6;
        column_ += 6;
        return true;
    }
    if (source_.mid(index_, 10).toLower() == "-setblock-") {
        appendToken(TokenKind::SetBlock, source_.mid(index_, 10));
        index_ += 10;
        column_ += 10;
        return true;
    }
    if (source_.mid(index_, 12).toLower() == "-startblock-") {
        appendToken(TokenKind::StartBlock, source_.mid(index_, 12));
        index_ += 12;
        column_ += 12;
        return true;
    }
    return false;
}

bool MeteorLexer::readMove()
{
    static const QRegularExpression moveRegex(
        "\\+(\\d+)(up|down|left|right)\\b",
        QRegularExpression::CaseInsensitiveOption);
    const auto match = moveRegex.match(source_, index_);
    if (!match.hasMatch() || match.capturedStart() != index_) {
        return false;
    }
    Token token;
    token.kind = TokenKind::Move;
    token.amount = match.captured(1).toInt();
    token.direction = match.captured(2).toLower();
    token.line = line_;
    token.column = column_;
    tokens_.append(token);
    const int length = match.capturedLength();
    index_ += length;
    column_ += length;
    return true;
}

bool MeteorLexer::readIdentifier()
{
    if (index_ >= source_.size() || !isIdentStart(source_[index_])) {
        return false;
    }
    const int start = index_;
    while (index_ < source_.size() && isIdentPart(source_[index_])) {
        ++index_;
        ++column_;
    }
    Token token;
    token.kind = TokenKind::Identifier;
    token.text = source_.mid(start, index_ - start);
    token.line = line_;
    token.column = column_ - token.text.size();
    tokens_.append(token);
    return true;
}

void MeteorLexer::appendToken(TokenKind kind, const QString &text)
{
    Token token;
    token.kind = kind;
    token.text = text;
    token.line = line_;
    token.column = column_;
    tokens_.append(token);
}

void MeteorLexer::error(const QString &message, int line, int column) const
{
    throw MeteorError(MeteorErrorKind::Lexer, message, line, column);
}
