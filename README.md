# ESP-42: Line Following Robot Platform

## Project Overview

ESP-42 is an advanced line-following robot platform built on the STM32 microcontroller architecture. The system combines precise motor control, PID-based navigation, infrared line detection, and real-time data visualization to create a versatile robotics platform suitable for education and experimentation.

## Demonstrations

<div style="display: flex; justify-content: space-between;">
  <div style="flex: 1; margin-right: 10px;">
    <strong>Speed Control</strong><br>
    <img src="asset/speedControl.gif" width="320" alt="Speed Control Demo">
  </div>
  <div style="flex: 1; margin-left: 10px;">
    <strong>Steering Mechanism</strong><br>
    <img src="asset/steering.gif" width="320" alt="Steering Demo">
  </div>
</div>

## Key Features

- **State-Based Control System**: Multiple operational modes including manual control, autonomous line following, sensor testing, and calibration
- **PID Control**: Dual PID controllers for precise speed regulation and steering adjustments
- **Differential Drive**: Two-motor system for smooth and accurate movement
- **Advanced Line Detection**: Six-sensor infrared array for robust line tracking
- **Real-Time Visualization**: Web-based application for monitoring sensor data and robot behavior
- **Multi-Language Support**: Interface available in both English and Chinese

## Hardware Components

- STM32 Microcontroller
- Dual DC Motors with Quadrature Encoders (QEI)
- Six Infrared Sensors (Analog) for Line Detection
- LCD Display (C12832)
- Push Button for Mode Selection (D4)
- Potentiometers for Manual Control (A0, A1)
- Bluetooth Serial Communication
- USB Serial Communication for Debugging

## Software Architecture

### Embedded Control System
- **Motor Control**: Precise speed and direction management via PWM with unipolar/bipolar modes
- **PID Controllers**: 
  - Speed PID (kp=0.08, ki=0.04, kd=0.004) for consistent velocity
  - Steering PID (kp=5, ki=0, kd=0.3) for accurate line tracking
- **State Machine**: Four operational states with different behaviors
- **Serial Communication**: Data transfer to PC/web interface via USB (115200 baud) and Bluetooth (9600 baud)
- **Low-Pass Filtering**: Applied to encoder readings for smoother speed measurements

### Web Visualization Application

<div align="center">
  <img src="asset/SensorDataVisual.png" width="640" alt="Web Visualization Interface">
  <p><em>Web-based sensor data visualization interface</em></p>
</div>

- **Real-Time Data Display**: Graphical representation of sensor readings and line position
- **Serial Communication**: Web Serial API for microcontroller connectivity
- **Responsive Interface**: Canvas-based visualization with intuitive controls
- **Multi-Platform**: Compatible with Chrome and Edge browsers

## Operational Modes

1. **STATE1**: Manual speed control mode using potentiometers with PID regulation
2. **STATE2**: Autonomous line following using infrared sensors and dual PID control
3. **STATE3**: Sensor testing and calibration mode with real-time display of all sensor values
4. **STATE4**: Rotation calibration (performs a specific turning sequence)

## Getting Started

### Running the Robot

1. Connect the power supply to the robot
2. The system starts in STATE1 (manual control mode)
3. Press the state change button (D4) to cycle through the different operation modes
4. Use potentiometers to adjust speed in manual mode

### Using the Web Visualization

1. Connect the STM32 to your computer via USB
2. Launch the web application:
   - Option 1: Double-click `launch_app.bat` (recommended)
   - Option 2: Manually open `index.html` in Chrome or Edge
3. Select the appropriate COM port and baud rate (default: 9600)
4. Click "Connect" to begin data visualization

## Project Structure

- `main.cpp`: Primary embedded system control logic
- `Motor.cpp/hpp`: Motor control implementation for DC motors
- `PIDController.cpp/hpp`: PID control algorithms for speed and steering
- `QEI.lib`: Quadrature Encoder Interface library for speed measurement
- `C12832.lib`: Library for the LCD display
- `read_raw_serial.py`: Python script for reading raw serial data
- `stm32_plotter.py`: Visualization tool for STM32 data
- `webApp/`: Visualization web application
  - `index.html`: Main application interface
  - `js/`: JavaScript implementation files
    - `app.js`: Main application logic
    - `serial.js`: Serial communication module
    - `visualization.js`: Data visualization functions
    - `i18n.js`: Internationalization support
  - `css/`: Styling resources
  - `demo.html`: Demonstration interface (no hardware required)

## Line Detection Algorithm

The system uses a weighted average approach for line position detection:
1. Six infrared sensors read reflectivity values (0.0-1.0)
2. Each sensor is assigned a position weight (-3 to +3)
3. Line position is calculated as the weighted average of sensor readings
4. When line is lost, the robot gradually reduces speed until line is reacquired

## Testing and Simulation

The project includes multiple testing options:

1. **Demo Mode**: Launch `demo.html` or use `launch_demo.bat` to simulate sensor behavior without hardware
2. **Python Test Scripts**:
   - `test_serial_data.py`: Generates random sensor data
   - `test_moving_line.py`: Simulates a moving line across sensors
   - `read_raw_serial.py`: Reads and displays raw serial data from the robot

## Physical Specifications

- Robot Dimensions: L=20.0cm, D=8.0cm (defined in main.cpp)
- Line Width: 17mm (±3mm)
- Sensor Dimensions: 10.2mm × 5.8mm
- Sensor Spacing: 10mm

## Development

This project combines embedded C++ programming with web technologies:

- C++ for STM32 microcontroller programming with Mbed framework
- HTML5 Canvas for visualization
- JavaScript for web application logic
- Serial communication for data exchange between robot and visualization application

## Future Improvements

- Additional PID tuning capabilities directly from the web interface
- Data logging and performance analysis
- Path mapping and navigation enhancements
- Support for more complex track layouts with intersections and branches
