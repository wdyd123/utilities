@echo off
chcp 65001 >nul
echo ========================================
echo 编译 serial.cpp
echo ========================================

cd /d "%~dp0"

REM 初始化 MSVC 环境
call "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1

cl.exe /EHsc /utf-8 /O2 /Fe:serial.exe serial.cpp

if %ERRORLEVEL% EQU 0 (
    echo.
    echo 编译成功！生成 serial.exe
    del serial.obj 2>nul
) else (
    echo.
    echo 编译失败！
)

echo.
pause
