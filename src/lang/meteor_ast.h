#pragma once

#include <QString>
#include <vector>

#include "meteor_error.h"

// Позиция элемента в исходнике — нужна для подсветки ошибок в редакторе.
struct SourcePos {
    int line = 1;
    int column = 1;
};

// Выражение METEOR: строка, целое число, переменная или (random ...).
struct Expr {
    enum class Kind { String, Integer, Variable, Random };

    Kind kind = Kind::String;
    QString text;       // строковый литерал или имя переменной
    int number = 0;     // целое значение
    int low = 0;        // границы random
    int high = 100;
    SourcePos pos;
};

// Одна инструкция языка. Поля используются в зависимости от kind.
struct Stmt {
    enum class Kind {
        Console,
        Window,
        Text,
        Input,
        Assign,
        If,
        Draw,
        Move
    };

    Kind kind = Kind::Console;
    SourcePos pos;

    Expr value;
    Expr left;
    Expr right;
    QString op;
    QString name;
    QString direction;

    int number = 0;   // ширина окна / количество шагов
    int number2 = 0;  // высота окна
    bool hasElse = false;
    std::vector<Stmt> thenBody;
    std::vector<Stmt> elseBody;

    bool hasCoord = false;
    int x = 0;
    int y = 0;
};

struct Program {
    std::vector<Stmt> statements;
};
