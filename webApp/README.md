# ESP-42 传感器可视化

纯 HTML / JavaScript Canvas 页面，提供中英文界面。无需 npm 安装或前端构建。

## 启动

在仓库根目录运行：

```powershell
python -m http.server 8000 --bind 127.0.0.1 --directory webApp
```

- [演示页](http://localhost:8000/demo.html)：无需硬件。位置滑块生成理想传感器读数，传感器滑块用于手动观察；显示的位置由读数计算。
- [串口页](http://localhost:8000/index.html)：用支持 Web Serial 的桌面 Chrome / Edge 连接硬件。

推荐通过 localhost 运行。浏览器的端口授权、波特率和读写流行为可参考 [Chrome Web Serial 文档](https://developer.chrome.com/docs/capabilities/serial)。

Windows 的 `launch_app.bat` / `launch_demo.bat` 保留为直接打开本地文件的快捷方式；遇到浏览器限制时使用上面的本地服务。

## 连接硬件

1. 固件进入 STATE2（循迹）或 STATE3（停机观察传感器），这两个模式输出传感器帧。
2. 选择已经授权的端口；选择“选择新端口…”后点击“连接”，会弹出浏览器授权窗口。
3. USB 波特率使用 **115200**。蓝牙的 9600 是命令通道，没有传感器遥测。
4. 点击“断开连接”释放端口。拔出设备或读取失败也会清理连接状态。
5. STATE1 输出速度日志；STATE4 不输出传感器帧。日志不会覆盖传感器测量值。页面只显示最后收到的有效帧，没有独立的遥测超时提示。

切换到不输出传感器帧的模式后，最后一帧会保持显示；断开连接时清空。没有数据时显示 `--`，丢线时显示“未检测到线”。

## 遥测协议

每帧是一行 ASCII 文本，以 LF 结束，也接受 CRLF：

```text
0:0.00 1:0.00 2:1.00 3:1.00 4:0.00 5:0.00 Line:2.50 Detected:1
```

| 字段 | 定义 |
| --- | --- |
| `0` 至 `5` | 六个标定、阈值处理后的传感器值，每项在 0–1 之间 |
| `Line` | 位置在 0–5 之间：0 是最左传感器，5 是最右，2.5 是中心 |
| `Detected` | 1 表示存在非零有效读数；0 表示丢线 |

计算顺序：

1. 原始 ADC 值乘以增益 `[1, 1, 1, 2.5, 1, 1]`，限制上限为 1；
2. 低于 0.3 的值置零；
3. `position = sum(index * value) / sum(value)`；
4. 总和为零时输出 `Line:2.50 Detected:0`。2.50 只是占位值，页面隐藏白线。

页面要求八个字段齐全且不重复，拒绝非数值、越界和检测标志与读数矛盾的帧。半帧会等待后续数据；超过 512 字符的整行被丢弃。普通调试日志不更新画面。

**协议升级需要配套使用本仓库当前固件和网页。** 旧固件使用负数位置且没有 `Detected` 字段，当前解析器不会兼容解释旧帧，避免把旧坐标悄悄画错。原网页快照见根目录 `webApp.7z`。

## 模拟数据

仅输出文本，不需要 pyserial：

```powershell
python webApp/test_moving_line.py
python webApp/test_serial_data.py
```

需要经串口发送时先安装根目录 `requirements.txt`，再指定端口：

```powershell
python webApp/test_moving_line.py --port COM10 --baud 115200 --cycle-time 5
```

发送程序与网页应连接串口对的两端，例如发送端 COM10、接收端 COM11，或通过两只相连的串口适配器。两个程序不能占用同一个 COM 端口。没有串口对时，直接使用演示页。

模拟器调用 `telemetry.py`；移动线模拟先生成理想标定读数，再反算原始值，避免把第 4 路增益施加两遍。网页演示的传感器滑块表示标定后的值。

## 验证与范围

```powershell
python tests/run_tests.py
```

从仓库根目录运行。共享样本会经过实际 C++ 格式化函数、Python 算法和 JavaScript 解析器；测试包含绘图坐标、分包、无效帧、断连和端口选择。

原车已拆除，当前修改没有硬件连接测试。页面用于观察，不提供远程 PID 调参或电机控制。历史截图与视频不代表修改后的实车效果。
