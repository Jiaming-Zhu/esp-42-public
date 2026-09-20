# 串口原始数据输出脚本 (Serial Raw Data Output Script)

这个脚本用于读取和显示STM32微控制器通过串口发送的原始数据，不进行任何解析或处理。它可以同时以字符串和十六进制格式显示数据，并支持记录到文件。

This script reads and displays raw data from an STM32 microcontroller via serial port without any parsing or processing. It can display data in both string and hexadecimal formats and supports logging to a file.

## 功能特点 (Features)

- 连接到指定的串口（COM端口）
- 以指定的波特率读取数据
- 将接收到的原始数据以多种格式显示：
  - 字符串形式（如果是可打印ASCII字符）
  - 十六进制形式（适用于所有数据，包括非ASCII字符）
- 支持数据记录到文件
- 支持命令行参数配置（端口、波特率、超时等）
- 支持数据过滤（只显示包含特定字符串的数据）
- 支持自动重连（当串口断开时自动尝试重新连接）
- 包含错误处理和用户友好的提示

## 安装依赖 (Install Dependencies)

```bash
pip install pyserial
```

或者使用项目的requirements.txt文件：

```bash
pip install -r requirements.txt
```

## 使用方法 (Usage)

基本用法：

```bash
python read_raw_serial.py
```

这将使用默认设置（COM10端口，115200波特率）连接到串口设备。

### 命令行参数 (Command Line Arguments)

可以使用以下命令行参数自定义脚本行为：

- `--port COM3` - 指定要使用的串口（默认：COM10）
- `--baud 115200` - 指定波特率（默认：115200）
- `--timeout 0.5` - 指定读取超时时间，单位为秒（默认：1）
- `--log data.txt` - 将数据记录到指定文件
- `--hex-only` - 仅显示十六进制格式，不显示字符串格式
- `--string-only` - 仅显示字符串格式，不显示十六进制格式
- `--raw` - 显示原始字节数据，有助于诊断问题
- `--debug` - 启用调试输出，显示详细的读取和处理信息
- `--buffer-size N` - 设置最大缓冲区大小，超过此大小将强制输出（默认：1024）
- `--data-timeout N` - 设置数据超时时间（秒），超过此时间将处理不完整数据（默认：0.05）
- `--no-timestamp` - 不显示时间戳
- `--filter "keyword"` - 只显示包含指定关键字的数据
- `--auto-reconnect` - 当连接断开时自动尝试重新连接

### 示例 (Examples)

1. 连接到COM3端口，波特率为115200：

```bash
python read_raw_serial.py --port COM3 --baud 115200
```

2. 将数据记录到文件：

```bash
python read_raw_serial.py --log serial_data.txt
```

3. 仅显示十六进制数据，不显示时间戳：

```bash
python read_raw_serial.py --hex-only --no-timestamp
```

4. 仅显示字符串数据：

```bash
python read_raw_serial.py --string-only
```

5. 只显示包含"sensor"关键字的数据：

```bash
python read_raw_serial.py --filter "sensor"
```

6. 启用自动重连功能：

```bash
python read_raw_serial.py --auto-reconnect
```

## 高级串口配置选项

脚本还支持以下高级串口配置选项：

- `--bytesize N` - 设置数据位（5-8，默认：8）
- `--parity X` - 设置奇偶校验（N=无, E=偶, O=奇, M=标记, S=空格，默认：N）
- `--stopbits N` - 设置停止位（1, 1.5, 2，默认：1）
- `--xonxoff` - 启用软件流控制（XON/XOFF）
- `--rtscts` - 启用硬件流控制（RTS/CTS）

## 改进的数据处理机制

脚本使用智能缓冲区管理来处理串口数据：

1. **持久化缓冲区**：缓冲区在整个会话期间保持，确保不会丢失部分数据
2. **多条件处理**：在以下情况下处理缓冲区数据：
   - 收到完整行（遇到换行符）
   - 缓冲区大小超过设定限制
   - 一段时间内没有收到新数据（超时）
3. **原始数据查看**：使用 `--raw` 选项可以查看接收到的原始字节，有助于诊断问题
4. **调试模式**：使用 `--debug` 选项可以查看详细的读取和处理信息

## 输出示例 (Output Examples)

### 标准模式

```
Attempting to open COM10 at 115200 baud...
Serial port COM10 opened successfully with settings:
  Baud: 115200, Data bits: 8, Parity: N, Stop bits: 1
  Flow control: None, None
Press Ctrl+C to stop
------------------------------------------------------------
[15:30:45.123] String: 0:0.45 1:0.67 2:0.89 3:0.34 4:0.12 5:0.78 Line:0.56
[15:30:45.123] Hex: 30 3A 30 2E 34 35 20 31 3A 30 2E 36 37 20 32 3A 30 2E 38 39 20 33 3A 30 2E 33 34 20 34 3A 30 2E 31 32 20 35 3A 30 2E 37 38 20 4C 69 6E 65 3A 30 2E 35 36 0A
```

### 仅字符串模式（使用 --string-only）

```
Attempting to open COM10 at 115200 baud...
Serial port COM10 opened successfully with settings:
  Baud: 115200, Data bits: 8, Parity: N, Stop bits: 1
  Flow control: None, None
Press Ctrl+C to stop
------------------------------------------------------------
[15:30:45.123] String: 0:0.45 1:0.67 2:0.89 3:0.34 4:0.12 5:0.78 Line:0.56
```

### 调试模式（使用 --debug --raw）

```
Attempting to open COM10 at 115200 baud...
Serial port COM10 opened successfully with settings:
  Baud: 115200, Data bits: 8, Parity: N, Stop bits: 1
  Flow control: None, None
Press Ctrl+C to stop
------------------------------------------------------------
Debug: Read 10 bytes
[15:30:45.123] Raw: 30 3A 30 2E 34 35 20 31 3A 30
Debug: Buffer size now 10 bytes
Debug: Read 15 bytes
[15:30:45.124] Raw: 2E 36 37 20 32 3A 30 2E 38 39 20 33 3A 30 2E 33
Debug: Buffer size now 25 bytes
Debug: Read 20 bytes
[15:30:45.125] Raw: 34 20 34 3A 30 2E 31 32 20 35 3A 30 2E 37 38 20 4C 69 6E 65 3A
Debug: Buffer size now 45 bytes
Debug: Read 5 bytes
[15:30:45.126] Raw: 30 2E 35 36 0A
Debug: Buffer size now 50 bytes
Debug: Newline found in buffer
[15:30:45.126] String: 0:0.45 1:0.67 2:0.89 3:0.34 4:0.12 5:0.78 Line:0.56
[15:30:45.126] Hex: 30 3A 30 2E 34 35 20 31 3A 30 2E 36 37 20 32 3A 30 2E 38 39 20 33 3A 30 2E 33 34 20 34 3A 30 2E 31 32 20 35 3A 30 2E 37 38 20 4C 69 6E 65 3A 30 2E 35 36 0A
```

## 处理断断续续数据的特性

新版脚本专门设计用于处理断断续续的数据传输：

1. **智能缓冲**：即使数据以小片段到达，也会被收集到一个缓冲区中，直到形成完整的逻辑单元
2. **超时处理**：如果数据传输中断，脚本会在超时后处理已收到的数据，而不是无限期等待
3. **原始数据查看**：通过 `--raw` 选项可以查看每个接收到的数据块的原始字节
4. **调试信息**：通过 `--debug` 选项可以查看详细的数据接收和处理过程

## 终止脚本 (Terminating the Script)

按下 `Ctrl+C` 可以随时终止脚本运行。脚本会自动关闭串口连接和日志文件（如果有）。

## 故障排除提示

如果您遇到数据显示问题：

1. 尝试使用 `--raw --debug` 选项查看原始数据接收情况
2. 调整 `--data-timeout` 值（增加或减少）以适应您的数据传输模式
3. 确保串口配置（波特率、数据位等）与STM32设置匹配
4. 如果数据仍然断断续续，考虑修改STM32代码，使用单个printf调用发送完整的行

## 与其他脚本的区别 (Differences from Other Scripts)

- 与 `stm32_plotter.py` 不同，此脚本不会解析或可视化数据
- 与 `test_serial_data.py` 不同，此脚本是接收数据而不是发送模拟数据
- 它可以帮助您调试STM32的串口输出，确保数据格式符合预期
