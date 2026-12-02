# MetCode Air 3.0 — C++ / Qt 6

MetCode Air — IDE для языка **METEOR** на C++20 / Qt 6. Теперь и интерфейс,
и сам язык работают в одном нативном приложении: Python и `meteor-backend.exe`
для запуска программ больше не нужны.

| Splash | Welcome |
|---|---|
| ![Splash](screenshot-splash.png) | ![Welcome](screenshot-welcome.png) |

![Workspace](screenshot-workspace.png)

## Что нового в v3

- интерфейс в духе VSCodium с фирменным зелёным градиентом;
- слева: логотип, Explorer, Search, Source Control, Run, Extensions,
  **Libraries (locked)**, **GitHub**, настройки и профиль;
- клик по логотипу открывает главную Welcome-вкладку;
- **Help → Документация** или `F1` открывает встроенную документацию проекта;
- справа: Air-панель с таймерами, временем/погодой, Ascii-питомцем и деревом
  проекта;
- новый логотип: чёрный квадрат с зелёным градиентом и белым `>_`;
- установщик Inno Setup и portable-сборка;
- если изменить файл во время выполнения, старый запуск останавливается,
  чтобы [input] не ждал данные от устаревшей версии программы.
- новый логотип: чёрный квадрат с зелёным градиентом и белым `>_`;
- установщик Inno Setup и portable-сборка.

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

Поддерживается весь текущий синтаксис:

```meteor
//start
//console
//window: 8x6

(text) "MetCode Air"
[input] -> #name
#hp = (random 20-80)

-if- (#name == "Arsen") {
    #hp = 999
} -else- {
    #hp = 1
}

+1right
(draw) "*"
(draw) 2y2x "★";
//end
```

Координатная запись `2y2x` означает `Y=2, X=2`. Каждая клетка холста — ровно
один шаг курсора. `(draw) 2y2x;` рисует `*` по умолчанию.

### Темы

17 встроенных тем: Carbon, Matrix, Emerald, Mint, Forest, Lime, Ocean,
Glacier, Violet, Magenta, Crimson, Ember, Gold, Graphite,
**Black / White**, **White / Black**, Paper.

- **View → Theme** — ручной выбор;
- **View → Live Theme** — утро Mint, день Carbon, вечер Forest, ночь Graphite;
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
Установщик: `C:\Users\Admin\MetCodeAir-Setup-3.0.1.exe`.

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

Результат: `dist\installer\MetCodeAir-Setup-3.0.1.exe`.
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
- В языке нет массивов, функций и циклов.
- Если Windows запрещает запись в папку проекта, MetCode покажет путь
  и попросит открыть проект в доступном месте.
