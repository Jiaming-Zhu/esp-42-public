@echo off
echo 正在启动红外传感器可视化演示...

REM 获取当前目录的绝对路径
set CURRENT_DIR=%~dp0
set HTML_FILE=%CURRENT_DIR%demo.html

REM 尝试使用Chrome打开应用
echo 尝试使用Chrome打开演示...
start chrome --new-window "file:///%HTML_FILE%"

REM 如果Chrome不可用，尝试使用Edge
if %ERRORLEVEL% NEQ 0 (
    echo Chrome不可用，尝试使用Edge...
    start msedge --new-window "file:///%HTML_FILE%"
)

echo.
echo 演示已启动！
echo 这个演示页面允许您：
echo 1. 使用滑块手动调整传感器读数和白线位置
echo 2. 点击"开始动画"按钮查看白线移动的动画效果
echo 3. 无需实际的STM32连接即可测试可视化效果
echo.
echo 按任意键退出...
pause > nul
