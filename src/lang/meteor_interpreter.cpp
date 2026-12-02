#include "meteor_interpreter.h"

#include <algorithm>
#include <random>

namespace {
constexpr int kMaxCanvasCells = 1'000'000;
}

void MeteorInterpreter::run(const Program &program)
{
    for (const Stmt &stmt : program.statements) {
        checkStop(stmt);
        execute(stmt);
    }
}

void MeteorInterpreter::checkStop(const Stmt &stmt)
{
    if (stopRequested_ && stopRequested_()) {
        throw MeteorError(MeteorErrorKind::Aborted,
                          "выполнение остановлено",
                          stmt.pos.line, stmt.pos.column);
    }
}

void MeteorInterpreter::execute(const Stmt &stmt)
{
    switch (stmt.kind) {
    case Stmt::Kind::Console:
        consoleMode_ = true;
        break;
    case Stmt::Kind::Window:
        createCanvas(stmt);
        break;
    case Stmt::Kind::Text:
        write(valueToString(evaluate(stmt.value)) + "\n");
        consoleUsed_ = true;
        break;
    case Stmt::Kind::Input: {
        if (!input_) {
            throw MeteorError(MeteorErrorKind::Runtime,
                              "[input] не получил данных (EOF)",
                              stmt.pos.line, stmt.pos.column);
        }
        QString raw = input_();
        while (raw.endsWith('\n') || raw.endsWith('\r')) {
            raw.chop(1);
        }
        variables_.insert(stmt.name, MeteorValue::string(raw));
        consoleUsed_ = true;
        break;
    }
    case Stmt::Kind::Assign:
        variables_.insert(stmt.name, evaluate(stmt.value));
        break;
    case Stmt::Kind::If: {
        const bool condition = test(stmt);
        const auto &body = condition ? stmt.thenBody : stmt.elseBody;
        for (const Stmt &nested : body) {
            checkStop(nested);
            execute(nested);
        }
        break;
    }
    case Stmt::Kind::Draw:
        draw(stmt);
        break;
    case Stmt::Kind::Move:
        move(stmt);
        break;
    }
}

void MeteorInterpreter::createCanvas(const Stmt &stmt)
{
    if (stmt.number <= 0 || stmt.number2 <= 0) {
        throw MeteorError(MeteorErrorKind::Runtime,
                          "размер холста должен быть положительным",
                          stmt.pos.line, stmt.pos.column);
    }
    const qint64 cells = qint64(stmt.number) * stmt.number2;
    if (cells > kMaxCanvasCells) {
        throw MeteorError(MeteorErrorKind::Runtime,
                          QString("холст слишком большой (максимум %1 клеток)")
                              .arg(kMaxCanvasCells),
                          stmt.pos.line, stmt.pos.column);
    }
    width_ = stmt.number;
    height_ = stmt.number2;
    canvas_.clear();
    canvas_.reserve(height_);
    for (int y = 0; y < height_; ++y) {
        QStringList row;
        row.reserve(width_);
        for (int x = 0; x < width_; ++x) {
            row.append(QStringLiteral(" "));
        }
        canvas_.append(row);
    }
    cursorX_ = 0;
    cursorY_ = 0;
    hasCanvas_ = true;
}

void MeteorInterpreter::draw(const Stmt &stmt)
{
    if (!hasCanvas_) {
        throw MeteorError(MeteorErrorKind::Runtime,
                          "(draw) требует //window",
                          stmt.pos.line, stmt.pos.column);
    }
    if (stmt.hasCoord) {
        if (stmt.x < 0 || stmt.x >= width_
            || stmt.y < 0 || stmt.y >= height_) {
            throw MeteorError(
                MeteorErrorKind::Runtime,
                QString("координата %1x%2 вне холста %3x%4")
                    .arg(stmt.x).arg(stmt.y).arg(width_).arg(height_),
                stmt.pos.line, stmt.pos.column);
        }
        cursorX_ = stmt.x;
        cursorY_ = stmt.y;
    }

    const QString text = valueToString(evaluate(stmt.value));
    if (text.contains('\n') || text.contains('\r')) {
        throw MeteorError(MeteorErrorKind::Runtime,
                          "(draw) не поддерживает перевод строки",
                          stmt.pos.line, stmt.pos.column);
    }
    const QVector<uint> codepoints = text.toUcs4();
    QStringList &row = canvas_[cursorY_];
    for (int offset = 0; offset < codepoints.size(); ++offset) {
        const int x = cursorX_ + offset;
        if (x >= width_) {
            break;
        }
        if (x >= 0) {
            const char32_t codepoint = codepoints[offset];
            row[x] = QString::fromUcs4(&codepoint, 1);
        }
    }
}

void MeteorInterpreter::move(const Stmt &stmt)
{
    if (!hasCanvas_) {
        throw MeteorError(MeteorErrorKind::Runtime,
                          QString("+%1%2 требует //window")
                              .arg(stmt.number).arg(stmt.direction),
                          stmt.pos.line, stmt.pos.column);
    }
    const int amount = stmt.number;
    if (stmt.direction == "up") {
        cursorY_ -= amount;
    } else if (stmt.direction == "down") {
        cursorY_ += amount;
    } else if (stmt.direction == "left") {
        cursorX_ -= amount;
    } else if (stmt.direction == "right") {
        cursorX_ += amount;
    }
    cursorX_ = std::clamp(cursorX_, 0, width_ - 1);
    cursorY_ = std::clamp(cursorY_, 0, height_ - 1);
}

MeteorValue MeteorInterpreter::evaluate(const Expr &expr)
{
    switch (expr.kind) {
    case Expr::Kind::String:
        return MeteorValue::string(expr.text);
    case Expr::Kind::Integer:
        return MeteorValue::integer(expr.number);
    case Expr::Kind::Variable:
        if (!variables_.contains(expr.text)) {
            throw MeteorError(MeteorErrorKind::Runtime,
                              QString("переменная #%1 не определена")
                                  .arg(expr.text),
                              expr.pos.line, expr.pos.column);
        }
        return variables_.value(expr.text);
    case Expr::Kind::Random: {
        std::uniform_int_distribution<int> dist(expr.low, expr.high);
        return MeteorValue::integer(dist(rng_));
    }
    }
    throw MeteorError(MeteorErrorKind::Runtime, "неизвестное выражение");
}

bool MeteorInterpreter::test(const Stmt &stmt)
{
    const MeteorValue left = evaluate(stmt.left);
    const MeteorValue right = evaluate(stmt.right);

    if (stmt.op == "==" || stmt.op == "!=") {
        bool equal = false;
        if (left.type == right.type) {
            equal = left.type == MeteorValue::Type::Integer
                        ? left.number == right.number
                        : left.text == right.text;
        }
        return stmt.op == "==" ? equal : !equal;
    }

    if (left.type != right.type) {
        throw MeteorError(
            MeteorErrorKind::Runtime,
            QString("нельзя сравнивать %1 и %2 оператором %3")
                .arg(typeName(left), typeName(right), stmt.op),
            stmt.pos.line, stmt.pos.column);
    }

    if (left.type == MeteorValue::Type::Integer) {
        if (stmt.op == ">") {
            return left.number > right.number;
        }
        if (stmt.op == "<") {
            return left.number < right.number;
        }
        if (stmt.op == ">=") {
            return left.number >= right.number;
        }
        if (stmt.op == "<=") {
            return left.number <= right.number;
        }
    } else {
        if (stmt.op == ">") {
            return left.text > right.text;
        }
        if (stmt.op == "<") {
            return left.text < right.text;
        }
        if (stmt.op == ">=") {
            return left.text >= right.text;
        }
        if (stmt.op == "<=") {
            return left.text <= right.text;
        }
    }
    throw MeteorError(MeteorErrorKind::Runtime,
                      QString("неизвестный оператор сравнения %1").arg(stmt.op),
                      stmt.pos.line, stmt.pos.column);
}

void MeteorInterpreter::write(const QString &text) const
{
    if (output_) {
        output_(text);
    }
}

QString MeteorInterpreter::valueToString(const MeteorValue &value)
{
    return value.type == MeteorValue::Type::Integer
               ? QString::number(value.number)
               : value.text;
}

QString MeteorInterpreter::typeName(const MeteorValue &value)
{
    return value.type == MeteorValue::Type::Integer ? "int" : "str";
}

QStringList MeteorInterpreter::canvasRows() const
{
    QStringList rows;
    for (const QStringList &row : canvas_) {
        rows.append(row.join(QString()));
    }
    return rows;
}
