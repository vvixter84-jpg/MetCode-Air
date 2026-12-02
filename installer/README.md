# MetCode Air 3.0 — установщик

1. Соберите приложение:

```bat
build.bat
deploy.bat
```

2. Установите [Inno Setup 6](https://jrsoftware.org/isdl.php).

3. Запустите `build_installer.bat` или откройте `MetCode.iss` в Inno Setup Compiler.

Готовый установщик появится в:

```text
dist\installer\MetCodeAir-Setup-3.0.1.exe
```

Установщик кладёт программу в `Program Files\MetCode Air`, создаёт ярлыки
в меню «Пуск» и (по желанию) на рабочем столе.
