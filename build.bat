@echo off
setlocal
set "PATH=C:\msys64\mingw64\bin;%PATH%"
cd /d "%~dp0"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/msys64/mingw64
if errorlevel 1 exit /b 1
cmake --build build
