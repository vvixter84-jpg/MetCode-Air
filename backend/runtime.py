#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""METEOR DSL v2.0: lexer, parser and tree-walking interpreter."""

from __future__ import annotations

import argparse
import random
import re
import sys
from dataclasses import dataclass
from enum import Enum, auto
from pathlib import Path
from typing import Callable, TextIO


# ---------------------------------------------------------------------------
# Errors
# ---------------------------------------------------------------------------


class MeteorError(Exception):
    """Base class for all METEOR errors with source coordinates."""

    def __init__(self, message: str, line: int | None = None,
                 column: int | None = None) -> None:
        super().__init__(message)
        self.message = message
        self.line = line
        self.column = column

    def __str__(self) -> str:
        if self.line is None:
            return self.message
        return f"{self.message} (строка {self.line}, столбец {self.column})"


class MeteorLexerError(MeteorError):
    pass


class MeteorParseError(MeteorError):
    pass


class MeteorRuntimeError(MeteorError):
    pass


class MeteorAborted(MeteorError):
    """Raised when the IDE asks a running program to stop."""


# ---------------------------------------------------------------------------
# Tokens and lexer
# ---------------------------------------------------------------------------


class TokenKind(Enum):
    START = auto()
    END = auto()
    CONSOLE = auto()
    WINDOW = auto()
    IF = auto()
    ELSE = auto()
    STRING = auto()
    NUMBER = auto()
    VAR = auto()
    IDENT = auto()
    LPAREN = auto()
    RPAREN = auto()
    LBRACE = auto()
    RBRACE = auto()
    LBRACKET = auto()
    RBRACKET = auto()
    ASSIGN = auto()
    ARROW = auto()
    COMPARE = auto()
    MINUS = auto()
    MOVE = auto()
    COORD = auto()
    SEMICOLON = auto()
    EOF = auto()


@dataclass(frozen=True, slots=True)
class Token:
    kind: TokenKind
    value: object
    line: int
    column: int


class MeteorLexer:
    """Converts METEOR source code into a list of tokens."""

    _VAR_RE = re.compile(r"#[^\W\d]\w*", re.UNICODE)
    _IDENT_RE = re.compile(r"[^\W\d]\w*", re.UNICODE)
    _NUMBER_RE = re.compile(r"\d+")
    _MOVE_RE = re.compile(r"\+(\d+)(up|down|left|right)\b", re.IGNORECASE)
    # Координата вида 2y2x: первое число — Y, второе — X.
    _COORD_RE = re.compile(r"(\d+)\s*y\s*(\d+)\s*x\b", re.IGNORECASE)

    _START_RE = re.compile(r"//\s*start\s*", re.IGNORECASE)
    _END_RE = re.compile(r"//\s*end\s*", re.IGNORECASE)
    _CONSOLE_RE = re.compile(r"//\s*console\s*", re.IGNORECASE)
    _WINDOW_RE = re.compile(
        r"//\s*window\s*:\s*(\d+)\s*[xх]\s*(\d+)\s*", re.IGNORECASE
    )
    _DIRECTIVE_WORD_RE = re.compile(
        r"//\s*([A-Za-zА-Яа-яЁё_]+)", re.UNICODE
    )

    _PUNCTUATION = {
        "(": TokenKind.LPAREN,
        ")": TokenKind.RPAREN,
        "{": TokenKind.LBRACE,
        "}": TokenKind.RBRACE,
        "[": TokenKind.LBRACKET,
        "]": TokenKind.RBRACKET,
        ";": TokenKind.SEMICOLON,
    }

    def __init__(self, source: str) -> None:
        # Некоторые редакторы сохраняют UTF-8 с BOM — убираем его,
        # чтобы BOM не считался неизвестным символом.
        self.source = source.lstrip("\ufeff")
        self.length = len(self.source)
        self.index = 0
        self.line = 1
        self.column = 1
        self.line_start = 0
        self.tokens: list[Token] = []

    def tokenize(self) -> list[Token]:
        self.index = 0
        self.line = 1
        self.column = 1
        self.line_start = 0
        self.tokens = []

        while True:
            self._skip_whitespace()
            if self.index >= self.length:
                break

            if self.source.startswith("//", self.index):
                self._read_comment_or_directive()
                continue

            char = self.source[self.index]
            if char == '"':
                self._read_string()
            elif char == "#":
                self._read_variable()
            elif char in self._PUNCTUATION:
                self._emit_single(self._PUNCTUATION[char])
            elif self._read_coord():
                continue
            elif char.isdigit():
                self._read_number()
            elif self._read_keyword():
                continue
            elif self._read_move():
                continue
            elif self.source.startswith("->", self.index):
                self._emit_fixed(TokenKind.ARROW, 2)
            elif self.source.startswith("==", self.index) or \
                    self.source.startswith("!=", self.index) or \
                    self.source.startswith(">=", self.index) or \
                    self.source.startswith("<=", self.index):
                self._emit_fixed(TokenKind.COMPARE, 2)
            elif char in "><":
                self._emit_single(TokenKind.COMPARE)
            elif char == "=":
                self._emit_single(TokenKind.ASSIGN)
            elif char == "-":
                self._emit_single(TokenKind.MINUS)
            elif self._read_identifier():
                continue
            else:
                self._error(f"неизвестный символ {char!r}")

        self.tokens.append(Token(TokenKind.EOF, None, self.line, self.column))
        return self.tokens

    # -- lexer helpers ------------------------------------------------------

    def _skip_whitespace(self) -> None:
        while self.index < self.length:
            char = self.source[self.index]
            if char in " \t\r":
                self.index += 1
                self.column += 1
            elif char == "\n":
                self.index += 1
                self.line += 1
                self.column = 1
                self.line_start = self.index
            else:
                break

    def _emit_single(self, kind: TokenKind) -> None:
        self.tokens.append(Token(kind, self.source[self.index],
                                 self.line, self.column))
        self.index += 1
        self.column += 1

    def _emit_fixed(self, kind: TokenKind, size: int) -> None:
        self.tokens.append(Token(kind, self.source[self.index:self.index + size],
                                 self.line, self.column))
        self.index += size
        self.column += size

    def _read_comment_or_directive(self) -> None:
        line_end = self.source.find("\n", self.index)
        if line_end == -1:
            line_end = self.length
        fragment = self.source[self.index:line_end].rstrip("\r")
        at_line_start = not self.source[self.line_start:self.index].strip()

        if at_line_start:
            match = self._START_RE.fullmatch(fragment)
            if match:
                self.tokens.append(Token(TokenKind.START, None,
                                          self.line, self.column))
            else:
                match = self._END_RE.fullmatch(fragment)
                if match:
                    self.tokens.append(Token(TokenKind.END, None,
                                              self.line, self.column))
                else:
                    match = self._CONSOLE_RE.fullmatch(fragment)
                    if match:
                        self.tokens.append(Token(TokenKind.CONSOLE, None,
                                                  self.line, self.column))
                    else:
                        match = self._WINDOW_RE.fullmatch(fragment)
                        if match:
                            width = int(match.group(1))
                            height = int(match.group(2))
                            self.tokens.append(Token(TokenKind.WINDOW,
                                                      (width, height),
                                                      self.line, self.column))
                        else:
                            word_match = self._DIRECTIVE_WORD_RE.match(fragment)
                            if word_match and word_match.group(1).lower() in {
                                "start", "end", "console", "window"
                            }:
                                self._error("неверный синтаксис директивы")

        self.column += len(fragment)
        self.index = line_end

    def _read_string(self) -> None:
        start_line, start_column = self.line, self.column
        self.index += 1
        self.column += 1
        chars: list[str] = []

        while self.index < self.length:
            char = self.source[self.index]

            if char == '"':
                self.index += 1
                self.column += 1
                self.tokens.append(Token(TokenKind.STRING, "".join(chars),
                                          start_line, start_column))
                return

            if char in "\r\n":
                raise MeteorLexerError(
                    "незакрытая строковая константа", start_line, start_column
                )

            if char == "\\":
                if self.index + 1 >= self.length:
                    raise MeteorLexerError(
                        "незавершённая escape-последовательность",
                        start_line, start_column,
                    )
                escape = self.source[self.index + 1]
                replacements = {
                    '"': '"', "\\": "\\", "n": "\n", "r": "\r", "t": "\t"
                }
                if escape not in replacements:
                    raise MeteorLexerError(
                        f"неизвестная escape-последовательность \\{escape}",
                        self.line, self.column,
                    )
                chars.append(replacements[escape])
                self.index += 2
                self.column += 2
                continue

            chars.append(char)
            self.index += 1
            self.column += 1

        raise MeteorLexerError(
            "незакрытая строковая константа", start_line, start_column
        )

    def _read_variable(self) -> None:
        match = self._VAR_RE.match(self.source, self.index)
        if not match:
            self._error("после '#' ожидается имя переменной")
        lexeme = match.group(0)
        self.tokens.append(Token(TokenKind.VAR, lexeme[1:],
                                 self.line, self.column))
        self.index = match.end()
        self.column += len(lexeme)

    def _read_number(self) -> None:
        match = self._NUMBER_RE.match(self.source, self.index)
        assert match is not None
        lexeme = match.group(0)
        self.tokens.append(Token(TokenKind.NUMBER, int(lexeme),
                                 self.line, self.column))
        self.index = match.end()
        self.column += len(lexeme)

    def _read_coord(self) -> bool:
        """Читает координату 2y2x и отдаёт пару (X, Y)."""
        match = self._COORD_RE.match(self.source, self.index)
        if not match:
            return False
        y = int(match.group(1))
        x = int(match.group(2))
        self.tokens.append(Token(TokenKind.COORD, (x, y),
                                 self.line, self.column))
        length = match.end() - self.index
        self.index = match.end()
        self.column += length
        return True

    def _read_keyword(self) -> bool:
        lowered = self.source[self.index:self.index + 6].lower()
        if lowered.startswith("-if-"):
            self._emit_fixed(TokenKind.IF, 4)
            return True
        if lowered.startswith("-else-"):
            self._emit_fixed(TokenKind.ELSE, 6)
            return True
        return False

    def _read_move(self) -> bool:
        match = self._MOVE_RE.match(self.source, self.index)
        if not match:
            return False
        amount = int(match.group(1))
        direction = match.group(2).lower()
        self.tokens.append(Token(TokenKind.MOVE, (amount, direction),
                                 self.line, self.column))
        lexeme_length = match.end() - self.index
        self.index = match.end()
        self.column += lexeme_length
        return True

    def _read_identifier(self) -> bool:
        match = self._IDENT_RE.match(self.source, self.index)
        if not match:
            return False
        lexeme = match.group(0)
        self.tokens.append(Token(TokenKind.IDENT, lexeme,
                                 self.line, self.column))
        self.index = match.end()
        self.column += len(lexeme)
        return True

    def _error(self, message: str) -> None:
        raise MeteorLexerError(message, self.line, self.column)


# ---------------------------------------------------------------------------
# AST
# ---------------------------------------------------------------------------


@dataclass(slots=True)
class Node:
    line: int
    column: int


@dataclass(slots=True)
class Literal(Node):
    value: str | int


@dataclass(slots=True)
class VarRef(Node):
    name: str


@dataclass(slots=True)
class RandomExpr(Node):
    low: int
    high: int


@dataclass(slots=True)
class Condition(Node):
    left: Value
    operator: str
    right: Value


@dataclass(slots=True)
class ConsoleStmt(Node):
    pass


@dataclass(slots=True)
class WindowStmt(Node):
    width: int
    height: int


@dataclass(slots=True)
class TextStmt(Node):
    value: Value


@dataclass(slots=True)
class InputStmt(Node):
    name: str


@dataclass(slots=True)
class AssignStmt(Node):
    name: str
    value: Value


@dataclass(slots=True)
class IfStmt(Node):
    condition: Condition
    then_body: list[Stmt]
    else_body: list[Stmt] | None


@dataclass(slots=True)
class DrawStmt(Node):
    value: Value
    x: int | None = None
    y: int | None = None


@dataclass(slots=True)
class MoveStmt(Node):
    amount: int
    direction: str


@dataclass(slots=True)
class Program:
    statements: list[Stmt]


Value = Literal | VarRef | RandomExpr
Stmt = (
    ConsoleStmt
    | WindowStmt
    | TextStmt
    | InputStmt
    | AssignStmt
    | IfStmt
    | DrawStmt
    | MoveStmt
)


# ---------------------------------------------------------------------------
# Parser
# ---------------------------------------------------------------------------


class MeteorParser:
    """Recursive-descent parser: tokens -> AST."""

    def __init__(self, tokens: list[Token]) -> None:
        self.tokens = tokens
        self.position = 0

    def parse(self) -> Program:
        self._expect(TokenKind.START, "программа должна начинаться с //start")
        statements: list[Stmt] = []

        while not self._check(TokenKind.END):
            if self._check(TokenKind.EOF):
                self._error(self._current(), "программа не завершена //end")
            statements.append(self._parse_statement())

        self._advance()  # //end
        if not self._check(TokenKind.EOF):
            self._error(self._current(), "после //end не должно быть кода")

        return Program(statements)

    # -- token helpers ------------------------------------------------------

    def _current(self) -> Token:
        return self.tokens[self.position]

    def _check(self, kind: TokenKind) -> bool:
        return self._current().kind is kind

    def _match(self, kind: TokenKind) -> bool:
        if self._check(kind):
            self._advance()
            return True
        return False

    def _advance(self) -> Token:
        token = self._current()
        if token.kind is not TokenKind.EOF:
            self.position += 1
        return token

    def _expect(self, kind: TokenKind, message: str) -> Token:
        if not self._check(kind):
            self._error(self._current(), message)
        return self._advance()

    def _expect_keyword(self, word: str, message: str) -> Token:
        token = self._expect(TokenKind.IDENT, message)
        if str(token.value).lower() != word:
            self._error(token, message)
        return token

    def _error(self, token: Token, message: str) -> None:
        raise MeteorParseError(message, token.line, token.column)

    # -- statements ---------------------------------------------------------

    def _parse_statement(self) -> Stmt:
        token = self._current()

        if self._match(TokenKind.IF):
            return self._parse_if(token)
        if self._match(TokenKind.CONSOLE):
            return ConsoleStmt(token.line, token.column)
        if self._match(TokenKind.WINDOW):
            width, height = token.value  # type: ignore[misc]
            return WindowStmt(token.line, token.column, width, height)
        if self._match(TokenKind.MOVE):
            amount, direction = token.value  # type: ignore[misc]
            return MoveStmt(token.line, token.column, amount, direction)
        if self._match(TokenKind.LPAREN):
            return self._parse_call_statement(token)
        if self._match(TokenKind.LBRACKET):
            return self._parse_input(token)
        if self._match(TokenKind.VAR):
            return self._parse_assignment(token)

        if self._check(TokenKind.ELSE):
            self._error(token, "-else- допустим только после -if-")
        self._error(token, "ожидалась инструкция")

    def _parse_call_statement(self, opening: Token) -> Stmt:
        name_token = self._expect(
            TokenKind.IDENT, "в скобках ожидалось text, draw или random"
        )
        name = str(name_token.value).lower()
        self._expect(TokenKind.RPAREN, "ожидалась закрывающая скобка ')'")

        if name == "text":
            return TextStmt(opening.line, opening.column, self._parse_value())
        if name == "draw":
            # Новый синтаксис: (draw) 2y2x "X"; — координата X/Y,
            # после координаты можно сразу указать символ.
            if self._check(TokenKind.COORD):
                coord = self._advance()
                x, y = coord.value  # type: ignore[misc]
                if self._match(TokenKind.SEMICOLON):
                    value = Literal(opening.line, opening.column, "*")
                else:
                    value = self._parse_value()
                    self._match(TokenKind.SEMICOLON)
                return DrawStmt(opening.line, opening.column, value, x, y)
            return DrawStmt(opening.line, opening.column, self._parse_value())
        if name == "random":
            self._error(name_token, "random используется только как значение")
        self._error(name_token, f"неизвестная команда ({name_token.value})")

    def _parse_input(self, opening: Token) -> InputStmt:
        self._expect_keyword("input", "ожидалась конструкция [input]")
        self._expect(TokenKind.RBRACKET, "ожидалась закрывающая скобка ']'")
        self._expect(TokenKind.ARROW, "после [input] ожидалось '->'")
        target = self._expect(
            TokenKind.VAR, "после '->' ожидалась переменная (#имя)"
        )
        return InputStmt(opening.line, opening.column, str(target.value))

    def _parse_assignment(self, variable: Token) -> AssignStmt:
        self._expect(TokenKind.ASSIGN, "после переменной ожидалось '='")
        return AssignStmt(variable.line, variable.column,
                          str(variable.value), self._parse_value())

    def _parse_if(self, token: Token) -> IfStmt:
        self._expect(TokenKind.LPAREN, "после -if- ожидалось '('")
        left = self._parse_value()
        operator_token = self._expect(
            TokenKind.COMPARE, "ожидался оператор сравнения"
        )
        right = self._parse_value()
        self._expect(TokenKind.RPAREN, "ожидалась закрывающая скобка ')'")

        condition = Condition(token.line, token.column,
                              left, str(operator_token.value), right)
        then_body = self._parse_block()
        else_body = self._parse_block() if self._match(TokenKind.ELSE) else None
        return IfStmt(token.line, token.column, condition, then_body, else_body)

    def _parse_block(self) -> list[Stmt]:
        self._expect(TokenKind.LBRACE, "ожидалась открывающая скобка '{'")
        body: list[Stmt] = []
        while not self._check(TokenKind.RBRACE):
            if self._check(TokenKind.EOF):
                self._error(self._current(), "блок не закрыт '}'")
            body.append(self._parse_statement())
        self._advance()
        return body

    # -- values -------------------------------------------------------------

    def _parse_value(self) -> Value:
        token = self._current()

        if self._match(TokenKind.STRING):
            return Literal(token.line, token.column, str(token.value))
        if self._match(TokenKind.NUMBER):
            return Literal(token.line, token.column, int(token.value))
        if self._match(TokenKind.VAR):
            return VarRef(token.line, token.column, str(token.value))
        if self._match(TokenKind.LPAREN):
            return self._parse_random(token)

        self._error(token, "ожидалось значение: строка, число, #переменная "
                           "или (random ...)")

    def _parse_random(self, opening: Token) -> RandomExpr:
        name_token = self._expect_keyword(
            "random", "после '(' ожидалось random"
        )

        if self._match(TokenKind.RPAREN):
            return RandomExpr(opening.line, opening.column, 0, 100)

        low_token = self._expect(TokenKind.NUMBER, "ожидалось начало диапазона")
        self._expect(TokenKind.MINUS, "в диапазоне ожидался '-'")
        high_token = self._expect(TokenKind.NUMBER, "ожидался конец диапазона")
        self._expect(TokenKind.RPAREN, "ожидалась закрывающая скобка ')'")

        low = int(low_token.value)
        high = int(high_token.value)
        if low > high:
            self._error(name_token,
                        f"неверный диапазон random {low}-{high}: "
                        "начало больше конца")
        return RandomExpr(opening.line, opening.column, low, high)


# ---------------------------------------------------------------------------
# Interpreter
# ---------------------------------------------------------------------------

MAX_CANVAS_CELLS = 1_000_000


class MeteorInterpreter:
    """Executes the AST. Canvas is a list of H rows, each W characters."""

    def __init__(
        self,
        program: Program,
        *,
        stdin: TextIO | None = None,
        stdout: TextIO | None = None,
        rng: random.Random | None = None,
        stop_requested: Callable[[], bool] | None = None,
    ) -> None:
        self.program = program
        self.stdin = stdin if stdin is not None else sys.stdin
        self.stdout = stdout if stdout is not None else sys.stdout
        self.rng = rng if rng is not None else random.Random()
        self.stop_requested = stop_requested

        self.variables: dict[str, str | int] = {}
        self.canvas: list[list[str]] | None = None
        self.width = 0
        self.height = 0
        self.cursor_x = 0
        self.cursor_y = 0
        self.console_mode = False
        self._console_used = False

    def run(self, render_canvas: bool = True) -> dict[str, str | int]:
        for statement in self.program.statements:
            self._execute(statement)
        if render_canvas:
            self._render_canvas()
        return self.variables

    # -- statements ---------------------------------------------------------

    def _execute(self, statement: Stmt) -> None:
        if self.stop_requested is not None and self.stop_requested():
            raise MeteorAborted("выполнение остановлено")
        if isinstance(statement, ConsoleStmt):
            self.console_mode = True
        elif isinstance(statement, WindowStmt):
            self._create_canvas(statement)
        elif isinstance(statement, TextStmt):
            self._write(f"{self._evaluate(statement.value)}\n")
            self._console_used = True
        elif isinstance(statement, InputStmt):
            self._read_input(statement)
        elif isinstance(statement, AssignStmt):
            self.variables[statement.name] = self._evaluate(statement.value)
        elif isinstance(statement, IfStmt):
            body = statement.then_body if self._test(statement.condition) \
                else statement.else_body
            if body is not None:
                for nested in body:
                    self._execute(nested)
        elif isinstance(statement, DrawStmt):
            self._draw(statement)
        elif isinstance(statement, MoveStmt):
            self._move(statement)
        else:  # pragma: no cover - all AST nodes are handled above
            raise MeteorRuntimeError(
                f"неизвестная инструкция {type(statement).__name__}",
                statement.line, statement.column,
            )

    def _create_canvas(self, statement: WindowStmt) -> None:
        if statement.width <= 0 or statement.height <= 0:
            raise MeteorRuntimeError(
                "размер холста должен быть положительным",
                statement.line, statement.column,
            )
        if statement.width * statement.height > MAX_CANVAS_CELLS:
            raise MeteorRuntimeError(
                f"холст слишком большой (максимум {MAX_CANVAS_CELLS} клеток)",
                statement.line, statement.column,
            )

        self.width = statement.width
        self.height = statement.height
        self.canvas = [[" "] * self.width for _ in range(self.height)]
        self.cursor_x = 0
        self.cursor_y = 0

    def _read_input(self, statement: InputStmt) -> None:
        self.stdout.flush()
        raw = self.stdin.readline()
        if raw == "":
            raise MeteorRuntimeError(
                "[input] не получил данных (EOF)",
                statement.line, statement.column,
            )
        self.variables[statement.name] = raw.rstrip("\r\n")
        self._console_used = True

    def _draw(self, statement: DrawStmt) -> None:
        if self.canvas is None:
            raise MeteorRuntimeError(
                "(draw) требует //window", statement.line, statement.column
            )

        # Координатная форма: (draw) 2y2x "X" или (draw) 2y2x;
        if statement.x is not None and statement.y is not None:
            x, y = statement.x, statement.y
            if not (0 <= x < self.width and 0 <= y < self.height):
                raise MeteorRuntimeError(
                    f"координата {x}x{y} вне холста "
                    f"{self.width}x{self.height}",
                    statement.line, statement.column,
                )
            self.cursor_x = x
            self.cursor_y = y

        text = str(self._evaluate(statement.value))
        if "\n" in text or "\r" in text:
            raise MeteorRuntimeError(
                "(draw) не поддерживает перевод строки",
                statement.line, statement.column,
            )

        # Drawing does not advance the cursor; only +N... commands do that.
        row = self.cursor_y
        for offset, char in enumerate(text):
            x = self.cursor_x + offset
            if x >= self.width:
                break
            if x >= 0:
                self.canvas[row][x] = char

    def _move(self, statement: MoveStmt) -> None:
        if self.canvas is None:
            raise MeteorRuntimeError(
                f"+{statement.amount}{statement.direction} требует //window",
                statement.line, statement.column,
            )

        amount = statement.amount
        if statement.direction == "up":
            self.cursor_y -= amount
        elif statement.direction == "down":
            self.cursor_y += amount
        elif statement.direction == "left":
            self.cursor_x -= amount
        elif statement.direction == "right":
            self.cursor_x += amount

        # Keep the cursor inside the canvas instead of raising IndexError later.
        self.cursor_x = min(max(self.cursor_x, 0), self.width - 1)
        self.cursor_y = min(max(self.cursor_y, 0), self.height - 1)

    # -- expressions --------------------------------------------------------

    def _evaluate(self, expression: Value) -> str | int:
        if isinstance(expression, Literal):
            return expression.value
        if isinstance(expression, VarRef):
            if expression.name not in self.variables:
                raise MeteorRuntimeError(
                    f"переменная #{expression.name} не определена",
                    expression.line, expression.column,
                )
            return self.variables[expression.name]
        if isinstance(expression, RandomExpr):
            return self.rng.randint(expression.low, expression.high)
        raise MeteorRuntimeError(  # pragma: no cover
            f"неизвестное выражение {type(expression).__name__}",
            expression.line, expression.column,
        )

    def _test(self, condition: Condition) -> bool:
        left = self._evaluate(condition.left)
        right = self._evaluate(condition.right)
        operator = condition.operator

        if operator == "==":
            return left == right
        if operator == "!=":
            return left != right

        if type(left) is not type(right):
            raise MeteorRuntimeError(
                f"нельзя сравнивать {type(left).__name__} и "
                f"{type(right).__name__} оператором {operator}",
                condition.line, condition.column,
            )

        if operator == ">":
            return left > right
        if operator == "<":
            return left < right
        if operator == ">=":
            return left >= right
        if operator == "<=":
            return left <= right
        raise MeteorRuntimeError(  # pragma: no cover
            f"неизвестный оператор сравнения {operator}",
            condition.line, condition.column,
        )

    # -- output -------------------------------------------------------------

    def _write(self, text: str) -> None:
        self.stdout.write(text)
        self.stdout.flush()

    def _render_canvas(self) -> None:
        if self.canvas is None:
            return
        if self._console_used:
            self._write("\n")
        for row in self.canvas:
            self._write("".join(row) + "\n")


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------


def parse_source(source: str) -> Program:
    """Tokenize and parse source without executing it."""
    return MeteorParser(MeteorLexer(source).tokenize()).parse()


def interpret_source(
    source: str,
    *,
    stdin: TextIO | None = None,
    stdout: TextIO | None = None,
    rng: random.Random | None = None,
    render_canvas: bool = True,
) -> MeteorInterpreter:
    program = parse_source(source)
    interpreter = MeteorInterpreter(
        program, stdin=stdin, stdout=stdout, rng=rng
    )
    interpreter.run(render_canvas=render_canvas)
    return interpreter


def _configure_stdio_utf8() -> None:
    """Keep Cyrillic output intact when stdout is redirected on Windows."""
    for stream in (sys.stdin, sys.stdout, sys.stderr):
        reconfigure = getattr(stream, "reconfigure", None)
        if reconfigure is None:
            continue
        try:
            reconfigure(encoding="utf-8")
        except (OSError, ValueError):
            pass


def main(argv: list[str] | None = None) -> int:
    _configure_stdio_utf8()
    argument_parser = argparse.ArgumentParser(
        description="Интерпретатор METEOR DSL v2.0"
    )
    argument_parser.add_argument("program", help="путь к .meteor файлу")
    args = argument_parser.parse_args(argv)

    path = Path(args.program)
    try:
        source = path.read_text(encoding="utf-8-sig")
    except (OSError, UnicodeError) as exc:
        print(f"Не удалось прочитать {path}: {exc}", file=sys.stderr)
        return 2

    try:
        interpret_source(source)
    except MeteorError as exc:
        print(f"Ошибка: {exc}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
