# 红外传感器可视化 Web 应用 / IR Sensor Visualization Web App

这是一个用于可视化 STM32 微控制器红外传感器数据的 Web 应用。应用通过串口接收 STM32 发送的传感器数据，并以图形方式显示传感器读数和白线位置。

This is a web application for visualizing infrared sensor data from an STM32 microcontroller. The application receives sensor data via serial port and displays the sensor readings and white line position graphically.

![应用截图](https://via.placeholder.com/800x400?text=红外传感器可视化)

## 功能特点 / Features

- 通过 Web Serial API 与 STM32 微控制器通信
- 可自定义串口和波特率设置
- 实时可视化六个红外传感器的读数（柱状图）
- 可视化白线位置（白色长方形）
- 按照实际物理尺寸比例显示传感器和白线
- 支持中英文双语界面，可随时切换

## 使用说明 / Instructions

### 系统要求 / System Requirements

- 支持 Web Serial API 的浏览器（Chrome 或 Edge）
- STM32 微控制器通过 USB 连接到计算机

- Browser that supports Web Serial API (Chrome or Edge)
- STM32 microcontroller connected to the computer via USB

### 启动应用 / Launching the Application

有两种方式启动应用：

#### 方式一：使用启动脚本（推荐）/ Method 1: Using Launch Script (Recommended)

1. 将 STM32 微控制器连接到计算机
2. 确保 STM32 运行正确的固件（发送传感器数据）
3. 双击 `launch_app.bat` 文件，应用将在 Chrome 或 Edge 浏览器中自动打开

1. Connect the STM32 microcontroller to the computer
2. Ensure the STM32 is running the correct firmware (sending sensor data)
3. Double-click the `launch_app.bat` file, the application will automatically open in Chrome or Edge browser

#### 方式二：手动打开 / Method 2: Manual Opening

1. 将 STM32 微控制器连接到计算机
2. 确保 STM32 运行正确的固件（发送传感器数据）
3. 使用 Chrome 或 Edge 浏览器手动打开 `index.html` 文件

1. Connect the STM32 microcontroller to the computer
2. Ensure the STM32 is running the correct firmware (sending sensor data)
3. Manually open the `index.html` file using Chrome or Edge browser

### 连接到 STM32 / Connecting to STM32

1. 点击"刷新端口"按钮获取可用的串口列表
2. 从下拉菜单中选择 STM32 所连接的 COM 端口
3. 设置正确的波特率（默认为 9600）
4. 点击"连接"按钮建立连接

1. Click the "Refresh Ports" button to get a list of available serial ports
2. Select the COM port connected to the STM32 from the dropdown menu
3. Set the correct baud rate (default is 9600)
4. Click the "Connect" button to establish the connection

### 断开连接 / Disconnecting

- 点击"断开连接"按钮断开与 STM32 的连接

- Click the "Disconnect" button to disconnect from the STM32

### 切换语言 / Switching Language

- 点击界面右上角的语言切换按钮（"English"/"中文"）可以在中英文界面之间切换

- Click the language toggle button in the top-right corner of the interface ("English"/"中文") to switch between Chinese and English interfaces

## 数据格式 / Data Format

STM32 应以以下格式通过串口发送数据：

The STM32 should send data via serial port in the following format:

```
0:0.xx 1:0.xx 2:0.xx 3:0.xx 4:0.xx 5:0.xx Line:0.xx
```

其中：
- `0:0.xx` 到 `5:0.xx` 是六个传感器的读数（范围 0.00 到 1.00）
- `Line:0.xx` 是计算得到的白线位置

Where:
- `0:0.xx` to `5:0.xx` are the readings of the six sensors (range 0.00 to 1.00)
- `Line:0.xx` is the calculated white line position

## 技术实现 / Technical Implementation

- HTML5 Canvas 用于图形可视化
- Web Serial API 用于串口通信
- 纯 JavaScript 实现，无需外部依赖
- 国际化支持（中英文）

- HTML5 Canvas for graphical visualization
- Web Serial API for serial communication
- Pure JavaScript implementation, no external dependencies
- Internationalization support (Chinese and English)

## 物理参数 / Physical Parameters

- 传感器尺寸：10.2mm × 5.8mm
- 传感器间距：10mm（1cm）
- 白线宽度：17mm（±3mm）

- Sensor dimensions: 10.2mm × 5.8mm
- Sensor spacing: 10mm (1cm)
- White line width: 17mm (±3mm)

## 文件结构 / File Structure

- `index.html` - 主 HTML 文件 / Main HTML file
- `demo.html` - 演示页面 / Demo page
- `css/styles.css` - 样式表 / Stylesheet
- `js/app.js` - 主应用逻辑 / Main application logic
- `js/serial.js` - 串口通信模块 / Serial communication module
- `js/visualization.js` - 可视化模块 / Visualization module
- `js/i18n.js` - 国际化模块 / Internationalization module
- `test_serial_data.py` - 随机数据测试脚本 / Random data test script
- `test_moving_line.py` - 移动白线模拟测试脚本 / Moving white line simulation script
- `launch_app.bat` - 应用启动脚本 / Application launch script
- `launch_demo.bat` - 演示启动脚本 / Demo launch script

## 测试方法 / Testing Methods

为了方便测试，项目提供了多种测试方法：

To facilitate testing, the project provides multiple testing methods:

### 演示模式（无需硬件）/ Demo Mode (No Hardware Required)

项目包含一个演示页面，可以在没有实际 STM32 硬件的情况下测试可视化效果：

The project includes a demo page that allows you to test the visualization without actual STM32 hardware:

1. 双击 `launch_demo.bat` 文件启动演示页面
2. 使用滑块手动调整传感器读数和白线位置
3. 点击"开始动画"按钮查看白线移动的动画效果

1. Double-click the `launch_demo.bat` file to start the demo page
2. Use the sliders to manually adjust sensor readings and white line position
3. Click the "Start Animation" button to see the animation of the moving white line

演示页面提供以下功能：
- 手动调整每个传感器的读数值
- 手动调整白线位置
- 自动动画模式，模拟白线在传感器阵列上移动
- 实时更新可视化效果
- 支持中英文界面切换

The demo page provides the following features:
- Manual adjustment of each sensor's reading value
- Manual adjustment of white line position
- Automatic animation mode, simulating a white line moving across the sensor array
- Real-time visualization updates
- Support for switching between Chinese and English interfaces

### Python 测试脚本

项目还包含两个 Python 测试脚本，用于通过串口发送模拟数据：

### 随机数据测试脚本 (test_serial_data.py)

这个脚本生成随机的传感器数据并通过串口发送，用于测试应用的基本功能。

使用方法：
```bash
# 安装依赖
pip install pyserial

# 运行脚本（默认使用 COM1 端口和 9600 波特率）
python test_serial_data.py

# 指定端口和波特率
python test_serial_data.py --port COM3 --baud 115200
```

### 移动白线模拟脚本 (test_moving_line.py)

这个脚本模拟一条白线在传感器阵列上左右移动，生成更真实的传感器数据。

使用方法：
```bash
# 安装依赖
pip install pyserial

# 运行脚本（默认使用 COM1 端口和 9600 波特率）
python test_moving_line.py

# 指定端口、波特率和循环时间
python test_moving_line.py --port COM3 --baud 115200 --cycle-time 5.0
```

参数说明：
- `--port`: 串口名称（默认：COM1）
- `--baud`: 波特率（默认：9600）
- `--interval`: 数据发送间隔，单位秒（默认：0.1）
- `--cycle-time`: 完成一个完整移动循环的时间，单位秒（默认：10.0）
