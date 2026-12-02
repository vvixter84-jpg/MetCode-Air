@echo off
setlocal
cd /d "%~dp0"
if not exist ".build-venv\Scripts\python.exe" (
    python -m venv .build-venv || exit /b 1
)
".build-venv\Scripts\python.exe" -m pip install --disable-pip-version-check --upgrade pyinstaller || exit /b 1
".build-venv\Scripts\python.exe" -m PyInstaller --noconfirm --clean --onedir --console ^
    --name meteor-backend --paths "%CD%\backend" ^
    --distpath "%CD%\backend" --workpath "%CD%\.backend-build" ^
    --specpath "%CD%\.backend-build" "%CD%\backend\server.py"
