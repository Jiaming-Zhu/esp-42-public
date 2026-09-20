# ESP-42 · 循迹小车与传感器可视化

一辆已经拆掉的小车，一份仍然可以读懂、运行和改进的代码。

ESP-42 是一个基于 STM32 / Mbed 的循迹实验项目：编码器测速、PWM 电机控制、六路红外传感器、PID 调速，以及用于观察数据的网页和 Python 工具。2025 年的演示保留在仓库中；这次整理修复控制与数据链路中的问题，并补上无需硬件的回归测试。

**当前定位：历史项目整理与软件验证。** 原车已拆除，开发板和电机驱动板的具体型号未确认。本次修改通过主机测试，未做目标板编译、烧录或实车验证。演示视频展示的是当时的原始实现，不是本次修改后的测试结果。

> English: An STM32/Mbed line-following robot archive with a browser visualizer and hardware-free regression tests. The original robot has been dismantled. The revised software is host-tested; board builds and physical behavior remain unverified.

## 当时的演示

| 速度控制 | 转向 |
| --- | --- |
| ![历史速度控制演示](asset/speedControl.gif) | ![历史转向演示](asset/steering.gif) |

[速度控制视频](asset/speedControl.mp4) · [转向视频](asset/steering.mp4)

![历史传感器可视化界面](asset/SensorDataVisual.png)

## 没有小车，也能运行

### 网页演示

安装 Python 3，在仓库根目录运行：

```powershell
python -m http.server 8000 --bind 127.0.0.1 --directory webApp
```

打开 [演示页面](http://localhost:8000/demo.html)。位置滑块会生成传感器读数；单独调节传感器也会重新计算位置。全部读数低于阈值时显示“未检测到线”，不再把丢线画成居中。

[串口页面](http://localhost:8000/index.html) 用于连接硬件；演示页不需要串口权限或 Python 第三方库。Windows 也可以使用 `webApp/launch_demo.bat` 打开演示文件。

### 回归测试

需要 Python 3、Node.js 18+，以及支持 C++11 的 `g++`。其他兼容编译器可通过 `CXX` 环境变量指定，例如 `clang++`。

```powershell
python tests/run_tests.py
```

测试无需安装 `pyserial` 或 `matplotlib`，覆盖：

- 电机正反转、输出限幅和停车；
- PID 饱和恢复、零目标停车、模式切换与状态复位；
- 旋转完成、暂停期间切换、单轮不动时超时退出；
- 丢线减速、重新发现线、测速时间间隔和编码器计数回绕；
- 同一组样本在 C++、Python 和网页间的格式与坐标一致性；
- 串口分包、坏帧、日志过滤、缓冲区上限、断开与重连；
- 白线位置绘制和端口选择交互。

`main.cpp` 还会使用硬件桩做语法编译。**硬件桩只验证代码接口，不能代替 Mbed 目标板构建或电气验证。** GitHub Actions 在 push / pull request 时运行同一条测试命令。

### Python 模拟数据

不传 `--port` 时只输出文本，不依赖串口库：

```powershell
python webApp/test_moving_line.py
python webApp/test_serial_data.py
```

这两个历史上以 `test_` 命名的文件是演示数据发生器；真正的回归测试在 `tests/`。

## 控制行为

| 模式 | 输入与行为 | 退出 |
| --- | --- | --- |
| STATE1：手动调速 | A0 电位器设置共同目标转速 0–600 RPM；反馈为两轮平均转速；零目标撤掉驱动 | 按键进入 STATE2 |
| STATE2：循迹 | 六路传感器估计位置；共同速度 PID 与转向 PID 组合成两轮命令；默认目标 60 RPM | 按键进入 STATE3；蓝牙 `T` / `t` 进入 STATE4 |
| STATE3：传感器观察 | 电机禁用，输出传感器遥测；旋转超时也进入这里 | 按键进入 STATE4 |
| STATE4：旋转实验 | 两轮命令为 +30% / −30%；每轮净计数绝对值都达到 1280 后停车等待 0.5 秒 | 等待后回到 STATE2；按键可立即切到 STATE1；10 秒未完成则进入 STATE3 |

上电从 STATE1 开始；电位器非零时会请求运动。D4 上升沿按键请求由主循环处理，带 150 ms 软件去抖。是否需要额外上拉/下拉取决于原硬件接线。

“1280 脉冲”保留自原项目，不对应已验证的固定转角。速度控制仍基于两轮平均值，没有升级为左右轮独立速度环。

## 本次整理修复了什么

| 原有问题 | 当前处理 |
| --- | --- |
| 将位置式 PID 输出再次累加，外部控制量持续增长 | 使用绝对输出；依据可用 PWM 范围限制积分；目标归零时复位并停车 |
| STATE3 禁用电机后，STATE4 没有重新使能 | 模式切换统一复位；每次更新返回完整电机命令和使能状态 |
| 负速度被电机类截为零 | 新增显式 `setSignedSpeed()`，在单极模式下设置方向和幅值 |
| 编码器读取后过一段时间才清零，丢失中间计数 | 使用累计计数做差；用实际采样间隔计算 RPM 和 PID |
| 固件与网页的位置坐标不同，模拟器分母也不同 | 全部统一为传感器索引 0–5，中心 2.5；分母为有效读数之和 |
| 网页把普通日志解析为全零数据 | 验证完整帧、字段范围和检测标志；坏帧不更新显示 |
| USB 默认波特率不一致 | 固件、网页和 Python 工具统一为 115200 |
| 旋转等待阻塞主循环、没有超时 | 非阻塞等待，按键仍可处理；未完成时超时退出 |

原有增益作为历史起点保留：速度 `0.08 / 0.04 / 0.004`，转向 `5 / 0 / 0.3`。位置坐标、PID 使用方式和采样处理已经修正，**这些参数不应被视为对新实现调好的参数**。

## 代码结构

```text
main.cpp                  Mbed 引脚、累计计数采样、按键、串口与输出
RobotController.*         可在主机测试的模式、调速、循迹与旋转逻辑
PIDController.*           不依赖 Mbed 的位置式 PID
Motor.*                   保留原 PWM 极性的驱动接口
ControlConfig.hpp         周期、阈值、传感器增益、旋转参数
LineSensors.hpp           标定、位置估计与遥测格式
webApp/                   网页、演示与 Python 模拟器
tests/                    C++ / Node 测试、共享样本、硬件桩、统一入口
read_raw_serial.py        原始串口观察与日志记录
stm32_plotter.py          STATE1 转速曲线
asset/                    原始演示素材
```

`webApp.7z` 是原始网页快照，作为历史文件保留。运行和开发请使用 `webApp/`，压缩包不随代码更新。

## 如果以后重新搭硬件

### 依赖与构建边界

固件使用旧版 Mbed API，包括 `Serial`、`AnalogIn`、`PwmOut` 和 `Timer::read_us()`。仓库保留了原依赖引用：

| 依赖 | 固定引用 |
| --- | --- |
| Mbed | `mbed.bld`：`176b8275d35d` |
| QEI | `QEI.lib`：`5c2ad81551aa706aff0867c640163fbcb484cce3` |
| C12832 | `C12832.lib`：`03069e3deaa4b9054ee5ef6db455fd9c09ea6b71` |

这些文件是依赖引用，不包含 SDK 或库源码。目前缺少已确认的板型、原工具链版本及完整工程配置，因此不提供假定可直接成功的烧录命令。恢复硬件构建需要：

1. 确认实际板型与下面的引脚映射；
2. 在兼容的 Mbed 工程中恢复上述依赖，启用 C++11 或以上；
3. 编译根目录的 `main.cpp`、`Motor.cpp`、`PIDController.cpp`、`RobotController.cpp`；
4. 排除 `tests/` 的硬件桩和测试入口；仓库已提供 `.mbedignore`；
5. 先核对 PWM 极性、方向、编码器符号及使能电平，再进行运动验证。

当前单极模式沿用 `PWM = 1 - |command| / 100`，正向方向脚为 0。没有电机驱动型号，无法确认它适用于其他驱动板；双极模式的电气行为也未在本次整理中验证。

### 原代码引脚映射

| 部件 | 引脚 |
| --- | --- |
| 电机 1：模式 / 方向 / PWM | D6 / D3 / D5 |
| 电机 2：模式 / 方向 / PWM | A2 / A4 / A3 |
| 电机共同使能 / 传感器使能 | PC_9 / PC_6 |
| 编码器 1 / 编码器 2 | PA_15、PC_8 / PB_14、PB_13 |
| 红外传感器 1–6 | PB_1、PC_5、PC_4、PC_0、PC_2、PC_3 |
| 速度电位器 / 模式按键 | A0 / D4 |
| LCD | D11、D13、D12、D7、D10 |
| USB 调试串口 | USBTX / USBRX，115200 baud |
| 蓝牙命令串口 | PA_11 / PA_12，9600 baud |

A1 曾被读取但未参与控制，本次移除了无效读取。编码器按 256 PPR × 4 = 1024 计数/转计算；电机 1 沿用相反安装方向的符号修正。传感器 4 的 2.5 倍增益保留自旧代码，需要结合新硬件重新标定。

### 串口工具

```powershell
python -m pip install -r requirements.txt
python read_raw_serial.py --port COM5 --baud 115200
python stm32_plotter.py --port COM5
```

COM5 只是示例，替换为实际端口。Python 观察器与网页不能同时占用同一串口。网页连接与完整帧定义见 [webApp/README.md](webApp/README.md)；原始日志工具的详细选项见 [read_raw_serial_README.md](read_raw_serial_README.md)。

这次整理留下了可重复的软件验证，也保留了当时作品的边界。未来如果重新搭车，新的实测结果可以从这里继续积累。
