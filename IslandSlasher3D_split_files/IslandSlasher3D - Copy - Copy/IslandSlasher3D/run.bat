@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"

for %%I in (.) do set "PROJNAME=%%~nxI"

echo ============================================
echo   Du an: %PROJNAME%
echo   Dang tim file .cpp trong toan bo thu muc...
echo ============================================
echo.

set "SOURCES="
for /r %%F in (*.cpp) do (
    set "SOURCES=!SOURCES! "%%F""
)

if "!SOURCES!"=="" (
    echo [LOI] Khong tim thay file .cpp nao. Kiem tra lai vi tri chay file nay.
    pause
    exit /b 1
)

echo Cac file se bien dich:
for /r %%F in (*.cpp) do echo   - %%F
echo.

echo ============================================
echo   Dang bien dich...
echo ============================================
echo.

g++ -std=c++17 -O2 -Iinclude !SOURCES! -o "%PROJNAME%.exe" -Llib -lraylib -lopengl32 -lgdi32 -lwinmm
if errorlevel 1 (
    echo.
    echo [LOI] Bien dich/Link that bai - xem thong bao loi phia tren.
    pause
    exit /b 1
)

echo.
echo ============================================
echo   Thanh cong! Dang chay %PROJNAME%.exe ...
echo ============================================
echo.

"%PROJNAME%.exe"

pause