#pragma once

#include <QString>
#include <exception>
#include <string>

// Категория ошибки помогает IDE отличить синтаксис от выполнения.
enum class MeteorErrorKind {
    Lexer,
    Parser,
    Runtime,
    Aborted
};

class MeteorError : public std::exception {
public:
    MeteorError(MeteorErrorKind kind, const QString &message,
                int line = -1, int column = -1)
        : kind_(kind), message_(message), line_(line), column_(column),
          what_(message.toStdString())
    {
    }

    MeteorErrorKind kind() const { return kind_; }
    const QString &message() const { return message_; }
    int line() const { return line_; }
    int column() const { return column_; }
    const char *what() const noexcept override { return what_.c_str(); }

private:
    MeteorErrorKind kind_;
    QString message_;
    int line_;
    int column_;
    std::string what_;
};
