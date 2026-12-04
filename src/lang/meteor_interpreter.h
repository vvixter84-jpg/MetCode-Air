#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>
#include <random>

#include "meteor_ast.h"

// Значение переменной METEOR: только строка или целое число.
struct MeteorValue {
    enum class Type { String, Integer };
    Type type = Type::String;
    QString text;
    int number = 0;

    static MeteorValue string(const QString &value)
    {
        MeteorValue v;
        v.type = Type::String;
        v.text = value;
        return v;
    }
    static MeteorValue integer(int value)
    {
        MeteorValue v;
        v.type = Type::Integer;
        v.number = value;
        return v;
    }
};

class MeteorInterpreter {
public:
    using OutputFn = std::function<void(const QString &)>;
    using InputFn = std::function<QString()>;
    using StopFn = std::function<bool()>;
    using PressFn = std::function<bool(const QString &)>;
    using ClearFn = std::function<void()>;

    void setOutput(OutputFn fn) { output_ = std::move(fn); }
    void setInput(InputFn fn) { input_ = std::move(fn); }
    void setStopRequested(StopFn fn) { stopRequested_ = std::move(fn); }
    void setPress(PressFn fn) { press_ = std::move(fn); }
    void setClear(ClearFn fn) { clear_ = std::move(fn); }

    void run(const Program &program);

    bool hasCanvas() const { return hasCanvas_; }
    int canvasWidth() const { return width_; }
    int canvasHeight() const { return height_; }
    QVector<QStringList> canvas() const { return canvas_; }
    QStringList canvasRows() const;

private:
    void execute(const Stmt &stmt);
    void checkStop(const Stmt &stmt);
    void createCanvas(const Stmt &stmt);
    void draw(const Stmt &stmt);
    void erase(const Stmt &stmt);
    void move(const Stmt &stmt);
    void executeBlock(const Stmt &stmt);
    MeteorValue evaluate(const Expr &expr);
    bool test(const Stmt &stmt);
    void write(const QString &text) const;
    static QString valueToString(const MeteorValue &value);
    static QString typeName(const MeteorValue &value);

    QHash<QString, MeteorValue> variables_;
    QHash<QString, QVector<MeteorValue>> groups_;
    QVector<QStringList> canvas_;
    std::vector<Stmt> blockBody_;
    bool hasBlock_ = false;
    int blockDepth_ = 0;
    int width_ = 0;
    int height_ = 0;
    int cursorX_ = 0;
    int cursorY_ = 0;
    bool hasCanvas_ = false;
    bool consoleMode_ = false;
    bool consoleUsed_ = false;
    OutputFn output_;
    InputFn input_;
    StopFn stopRequested_;
    PressFn press_;
    ClearFn clear_;
    std::mt19937 rng_{std::random_device{}()};
};
