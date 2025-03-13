@echo off
echo 正在启动红外传感器可视化应用...

REM 获取当前目录的绝对路径
set CURRENT_DIR=%~dp0
set HTML_FILE=%CURRENT_DIR%index.html

REM 尝试使用Chrome打开应用
echo 尝试使用Chrome打开应用...
start chrome --new-window "file:///%HTML_FILE%"

REM 如果Chrome不可用，尝试使用Edge
if %ERRORLEVEL% NEQ 0 (
    echo Chrome不可用，尝试使用Edge...
    start msedge --new-window "file:///%HTML_FILE%"
)

echo.
echo 应用已启动！请注意：
echo 1. 只有Chrome和Edge浏览器支持Web Serial API
echo 2. 如果您想测试应用，可以运行test_moving_line.py脚本
echo 3. 使用前请确保已安装pyserial库：pip install pyserial
echo.
echo 按任意键退出...
pause > nul
