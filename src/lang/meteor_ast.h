#pragma once

#include <QString>
#include <memory>
#include <vector>

#include "meteor_error.h"

// Позиция элемента в исходнике — нужна для подсветки ошибок в редакторе.
struct SourcePos {
    int line = 1;
    int column = 1;
};

// Выражение METEOR: литерал, переменная, группа, random,
// бинарная/унарная математическая операция.
struct Expr {
    enum class Kind {
        String,
        Integer,
        Variable,
        Group,
        Random,
        Binary,
        Unary
    };

    Kind kind = Kind::String;
    QString text;       // строковый литерал, имя переменной или группы
    int number = 0;     // целое значение
    int low = 0;        // границы random
    int high = 100;
    QString op;         // оператор бинарного/унарного выражения
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;
    bool hasIndex = false;
    int index = 0;      // индекс элемента группы
    SourcePos pos;
};

// Одна инструкция языка. Поля используются в зависимости от kind.
struct Stmt {
    enum class Kind {
        Console,
        Clear,
        Window,
        Text,
        Input,
        Assign,
        GroupAssign,
        If,
        Draw,
        Erase,
        Move,
        SetBlock,
        StartBlock
    };

    Kind kind = Kind::Console;
    SourcePos pos;

    Expr value;
    Expr left;
    Expr right;
    Expr pressKey;
    QString op;
    QString name;
    QString direction;

    int number = 0;   // ширина окна / количество шагов
    int number2 = 0;  // высота окна
    bool hasElse = false;
    bool isPress = false;
    std::vector<Stmt> thenBody;
    std::vector<Stmt> elseBody;
    std::vector<Expr> values; // значения группы ##name = ...

    bool hasCoord = false;
    int x = 0;
    int y = 0;
};

struct Program {
    std::vector<Stmt> statements;
};
