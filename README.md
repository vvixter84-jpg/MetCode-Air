# MetCode Air 3.2 — C++ / Qt 6 · METEOR 2.4

MetCode Air — IDE для языка **METEOR** на C++20 / Qt 6. Интерфейс и сам язык
работают в одном нативном приложении: Python и `meteor-backend.exe` для
запуска программ не нужны.

| Splash | Welcome |
|---|---|
| ![Splash](screenshot-splash.png) | ![Welcome](screenshot-welcome.png) |

![Workspace](screenshot-workspace.png)

## Что нового в 3.2 / METEOR 2.4

- **New Year** — первая тема в списке, с меткой **LIVE**, падающим снегом
  и красно-зелёными акцентами;
- в декабре **View → Live Theme** автоматически включает новогоднюю тему;
- **математика**: `+`, `-`, `*`, `/`, переменные и скобки;
- **группы**: `##cars = red white` и доступ `##cars[0]`;
- **проверка клавиш**: `-if- ([press] "w") { ... }`;
- **очистка терминала**: `//clear`;
- **макросы-блоки**: `-setblock- { ... }` и вызов `-startblock-`;
- **новая система координат**: `(draw) "3x 3y *"` — сначала X, потом Y;
- **стирание**: `(erase) "3x 3y"`;
- **комментарии `@`** до конца строки;
- новая подсветка: `()` фиолетовые, `[]` зелёные, `#`/`##` синие,
  `//`/`@` красные, `+-` и математика жёлтые.

### Интерфейс

- VSCodium-подобная Activity Bar, Explorer, Search, Run и панель снизу;
- клик по логотипу открывает главную **Welcome**-вкладку;
- **Help → Документация** или `F1` — встроенная документация;
- справа Air-панель: таймеры, время/погода, Ascii-питомец и дерево проекта.

### Air-виджеты

- **Timers** — Pomodoro и перерыв, добавление своих таймеров, пауза/сброс.
  Обновление через `QTimer` раз в секунду.
- **Время и погода** — часы, дата на русском и нарисованная QPainter иконка.
  Погода пока локальная заглушка.
- **Ascii Pet** — котик просыпается от клавиатуры/мыши, засыпает после
  бездействия, его можно погладить.
- **Project** — компактное дерево файлов текущего проекта.

### METEOR на C++

Рантайм перенесён в `src/lang/`:

```text
meteor_lexer.cpp      токены и позиции
meteor_parser.cpp     рекурсивный спуск, AST
meteor_interpreter.cpp выполнение, переменные, ввод, холст
MeteorRunner          QThread + сигналы для UI
```

Поддерживается весь текущий синтаксис METEOR 2.4:

```meteor
//start
//console
//window: 10x6

(text) "MetCode Air 3.1"
#a = 10
#b = 3
(text) #a + #b * 2

##cars = red white "dark blue"
(text) ##cars[1]

[input] -> #name
-if- (#name == "Arsen") {
    (text) "Привет, создатель!"
}

-setblock- {
    (text) "Это блок"
}
-startblock-

(draw) "3x 3y *"
(erase) "2x 1y"
-if- ([press] "w") { (text) "W нажата" }

//clear
(text) "После очистки"
//end
```

Новая координатная запись `"3x 3y *"` означает `X=3, Y=3`. Старая запись
`2y3x` (сначала Y) пока поддерживается для совместимости. `@` и `//` —
комментарии до конца строки.

Готовый пример всех возможностей: `demo_project/meteor24.meteor`.

### Темы

18 встроенных тем: **New Year ❄ LIVE**, Carbon, Matrix, Emerald, Mint,
Forest, Lime, Ocean, Glacier, Violet, Magenta, Crimson, Ember, Gold,
Graphite, **Black / White**, **White / Black**, Paper.

- **New Year** — первая тема, тёмно-еловая, с падающим снегом,
  красно-зелёными акцентами и меткой **LIVE** в меню;
- **View → Theme** — ручной выбор;
- **View → Live Theme** — в декабре включает New Year, в остальное время
  утро Mint, день Carbon, вечер Forest, ночь Graphite;
- **Custom Themes** — `themes.ini` рядом с `MetCode.exe`.
  Пример: `themes.example.ini`.

```ini
[my-theme]
name = My Theme
dark = true
bg = #05070a
panel = #090d12
surface = #0d141b
text = #eaf6ff
muted = #8aa0b2
accent = #72f1b8
accentSoft = #2bbf86
accentLight = #b6ffd8
accentDark = #116b48
string = #a9e7c4
```

## Документация

Встроенная документация открывается через **Help → Документация** или `F1`.

![Docs](screenshot-docs.png)

## Запуск

Готовая сборка лежит вне рабочей папки-песочницы:

```text
C:\Users\Admin\MetCode\MetCode.exe
```

Архив: `C:\Users\Admin\MetCode-Windows.zip`.
Установщик: `C:\Users\Admin\MetCodeAir-Setup-3.2.0.exe`.

Можно открыть проект сразу:

```bat
MetCode.exe C:\path\to\project
MetCode.exe C:\path\to\project --run
```

## Сборка

Нужны MSYS2 MinGW-w64, Qt 6, CMake и Ninja. Python для сборки приложения
больше не требуется.

```bat
build.bat
deploy.bat
```

`deploy.bat` создаёт `dist\MetCode`. Запускать приложение из рабочей
папки-песочницы нельзя: Windows ограничит запись в проекты за её пределами.

## Installer

Конфигурация Inno Setup: `installer\MetCode.iss`.

```bat
installer\build_installer.bat
```

Результат: `dist\installer\MetCodeAir-Setup-3.2.0.exe`.
Установщик кладёт программу в `Program Files\MetCode Air`, создаёт ярлыки
в меню «Пуск» и (по желанию) на рабочем столе.

## Архитектура

```text
MetCode.exe (C++20 / Qt 6 Widgets)
├── Splash + Workspace
│   ├── Welcome / Explorer / Search / Air widgets
│   ├── editor tabs + Problems / Terminal / Canvas
│   └── menu bar + activity bar + status bar
├── src/lang/ — лексер, парсер, интерпретатор METEOR
└── MeteorRunner — QThread + сигналы
```

Старая Python-версия рантайма осталась в `backend/` только как reference
для сравнения. В portable-сборку и установщик она не входит.

## Ограничения

- MetScript пока только заготовка.
- Погода — локальная заглушка без API.
- Нет LSP, отладчика, git-панели и полноценных расширений.
- Libraries специально закрыты до следующего обновления.
- Группы — плоский список значений; нет вложенных массивов, функций и циклов.
- Если Windows запрещает запись в папку проекта, MetCode покажет путь
  и попросит открыть проект в доступном месте.
