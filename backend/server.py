#!/usr/bin/env python3
"""JSON-lines backend for the MetCode C++ frontend."""

from __future__ import annotations

import json
import queue
import sys
import threading
import time
import traceback
from typing import TextIO

from runtime import (
    MeteorAborted,
    MeteorError,
    MeteorInterpreter,
    parse_source,
)


def emit(payload: dict) -> None:
    with _write_lock:
        sys.stdout.write(json.dumps(payload, ensure_ascii=False) + "\n")
        sys.stdout.flush()


_write_lock = threading.Lock()
_input_queue: queue.Queue = queue.Queue()
_stop_event = threading.Event()
_run_lock = threading.Lock()
_running = False


class QueueReader:
    def readline(self, _size: int = -1) -> str:
        if _stop_event.is_set():
            raise MeteorAborted("выполнение остановлено")
        emit({"type": "input_request"})
        while True:
            if _stop_event.is_set():
                raise MeteorAborted("выполнение остановлено")
            try:
                value = _input_queue.get(timeout=0.08)
            except queue.Empty:
                continue
            if value is None:
                raise MeteorAborted("выполнение остановлено")
            return str(value) + "\n"

    def read(self, _size: int = -1) -> str:
        return self.readline()


class QueueWriter:
    def write(self, text: str) -> int:
        if text:
            emit({"type": "output", "text": text})
        return len(text)

    def flush(self) -> None:
        return None

    def isatty(self) -> bool:
        return False


def run_program(source: str) -> None:
    global _running
    started = time.perf_counter()
    interpreter: MeteorInterpreter | None = None
    status = "ok"
    error: dict | None = None
    try:
        program = parse_source(source)
        interpreter = MeteorInterpreter(
            program,
            stdin=QueueReader(),
            stdout=QueueWriter(),
            stop_requested=_stop_event.is_set,
        )
        interpreter.run(render_canvas=False)
    except MeteorAborted:
        status = "stopped"
    except MeteorError as exc:
        status = "error"
        error = {
            "message": exc.message,
            "line": exc.line,
            "column": exc.column,
            "category": (
                "Синтаксис"
                if exc.__class__.__name__ in {"MeteorLexerError", "MeteorParseError"}
                else "Выполнение"
            ),
        }
    except Exception:
        status = "error"
        error = {
            "message": traceback.format_exc(),
            "line": None,
            "column": None,
            "category": "Внутренняя",
        }
    finally:
        if interpreter is not None and interpreter.canvas is not None:
            emit({
                "type": "canvas",
                "width": interpreter.width,
                "height": interpreter.height,
                "rows": ["".join(row) for row in interpreter.canvas],
            })
        emit({
            "type": "done",
            "status": status,
            "elapsed": round(time.perf_counter() - started, 3),
            "error": error,
        })
        with _run_lock:
            _running = False


def start_run(source: str) -> None:
    global _running
    with _run_lock:
        if _running:
            emit({"type": "error", "message": "Программа уже выполняется"})
            return
        _running = True
        _stop_event.clear()
        while True:
            try:
                _input_queue.get_nowait()
            except queue.Empty:
                break
    threading.Thread(target=run_program, args=(source,), daemon=True).start()


def main() -> None:
    for stream in (sys.stdin, sys.stdout):
        try:
            stream.reconfigure(encoding="utf-8")
        except Exception:
            pass
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            message = json.loads(line)
        except json.JSONDecodeError as exc:
            emit({"type": "error", "message": f"Некорректный JSON: {exc}"})
            continue
        kind = message.get("type")
        if kind == "run":
            start_run(str(message.get("source", "")))
        elif kind == "input":
            _input_queue.put(str(message.get("value", "")))
        elif kind == "stop":
            _stop_event.set()
            _input_queue.put(None)
        elif kind == "ping":
            emit({"type": "pong"})
        elif kind == "quit":
            _stop_event.set()
            _input_queue.put(None)
            return
        else:
            emit({"type": "error", "message": f"Неизвестная команда: {kind}"})


if __name__ == "__main__":
    main()
