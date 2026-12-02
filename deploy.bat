@echo off
setlocal
set "PATH=C:\msys64\mingw64\bin;%PATH%"
cd /d "%~dp0"
set "DIST=%CD%\dist\MetCode"
if exist "%CD%\dist" rmdir /s /q "%CD%\dist"
mkdir "%DIST%"
copy /y build\MetCode.exe "%DIST%\MetCode.exe" >nul || exit /b 1
windeployqt --release --no-translations "%DIST%\MetCode.exe" || exit /b 1
for %%D in (
    libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll
    libbrotlidec.dll libbrotlicommon.dll libbz2-1.dll
    zlib1.dll libzstd.dll libdouble-conversion.dll libb2-1.dll
    libicuin78.dll libicuuc78.dll libicudt78.dll
    libpcre2-16-0.dll libpcre2-8-0.dll
    libfreetype-6.dll libharfbuzz-0.dll libgraphite2.dll
    libpng16-16.dll libjpeg-8.dll libmd4c.dll
    libglib-2.0-0.dll libgio-2.0-0.dll libgobject-2.0-0.dll
    libgmodule-2.0-0.dll libffi-8.dll libintl-8.dll libiconv-2.dll
) do (
    if exist "C:\msys64\mingw64\bin\%%D" copy /y "C:\msys64\mingw64\bin\%%D" "%DIST%\%%D" >nul
)
xcopy /e /i /y sample_project "%DIST%\sample_project" >nul || exit /b 1
xcopy /e /i /y demo_project "%DIST%\demo_project" >nul || exit /b 1
xcopy /e /i /y LICENSES "%DIST%\LICENSES" >nul
copy /y THIRD_PARTY_NOTICES.txt "%DIST%\THIRD_PARTY_NOTICES.txt" >nul
copy /y README.md "%DIST%\README.md" >nul
copy /y themes.example.ini "%DIST%\themes.example.ini" >nul
copy /y screenshot-*.png "%DIST%\" >nul
echo Done: %DIST%\MetCode.exe
