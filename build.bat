@echo off
echo ========================================
echo   Building PDF Invoice Service
echo ========================================

REM Add w64devkit to PATH
set PATH=C:\w64devkit\bin;%PATH%

echo.
echo Compiling...
g++ -std=c++17 -I./src -I./external/cpp-httplib -I./external/json/include -o pdf_service.exe src/main.cpp -lws2_32 -O2

if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo.
echo ========================================
echo   Build completed successfully!
echo ========================================
echo Run: pdf_service.exe
echo.
pause
