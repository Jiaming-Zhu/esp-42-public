"""
Moving White Line Simulator

This script simulates an STM32 microcontroller sending infrared sensor data
for a white line moving across the sensor array. It generates realistic
sensor readings based on the line's position and calculates the weighted average.

Usage:
1. Install pyserial: pip install pyserial
2. Run the script: python test_moving_line.py
3. Connect the web application to the specified COM port
"""

import serial
import time
import math
import argparse

def main():
    # Parse command line arguments
    parser = argparse.ArgumentParser(description='Moving White Line Simulator')
    parser.add_argument('--port', type=str, default='COM1', help='Serial port to use (default: COM1)')
    parser.add_argument('--baud', type=int, default=9600, help='Baud rate (default: 9600)')
    parser.add_argument('--interval', type=float, default=0.1, help='Data send interval in seconds (default: 0.1)')
    parser.add_argument('--cycle-time', type=float, default=10.0, help='Time for a complete cycle in seconds (default: 10.0)')
    args = parser.parse_args()

    try:
        # Open serial port
        ser = serial.Serial(args.port, args.baud, timeout=1)
        print(f"Serial port {args.port} opened at {args.baud} baud")
        print("Press Ctrl+C to stop")

        # Physical parameters (in mm)
        sensor_spacing = 10.0  # 10mm between sensors
        line_width = 17.0      # 17mm line width
        
        # Sensor positions (in mm)
        sensor_positions = [i * sensor_spacing for i in range(6)]
        
        # Weights for calculating line position
        weights = [0, 1, 2, 3, 4, 5]
        weight_sum = sum(weights)
        
        # Start time
        start_time = time.time()
        
        while True:
            # Calculate elapsed time
            elapsed = time.time() - start_time
            
            # Calculate line position (oscillates between -10mm and 60mm)
            # This gives us a line that moves from before the first sensor to after the last sensor
            cycle_position = (elapsed % args.cycle_time) / args.cycle_time
            if cycle_position < 0.5:
                # Moving right
                line_center = -10 + cycle_position * 2 * 70
            else:
                # Moving left
                line_center = 60 - (cycle_position - 0.5) * 2 * 70
            
            # Calculate sensor readings based on line position
            sensor_data = []
            for pos in sensor_positions:
                # Distance from sensor to line center
                distance = abs(pos - line_center)
                
                # If the sensor is within the line width, it will have a reading
                # The reading is highest when the line is centered on the sensor
                if distance < line_width / 2:
                    # Full reading when centered, decreasing as it moves away
                    reading = 1.0 - (distance / (line_width / 2)) * 0.8
                else:
                    # Small reading for background
                    reading = 0.05
                
                sensor_data.append(reading)
            
            # Calculate weighted average to determine line position
            weighted_sum = sum(sensor_data[i] * weights[i] for i in range(6))
            total_intensity = sum(sensor_data)
            
            # Avoid division by zero
            if total_intensity > 0:
                line_position = weighted_sum / weight_sum
            else:
                line_position = 0
            
            # Format data string
            data_str = " ".join([f"{i}:{sensor_data[i]:.2f}" for i in range(6)])
            data_str += f" Line:{line_position:.2f}"
            
            # Send data
            ser.write((data_str + "\n").encode())
            print(f"Sent: {data_str} (Line at {line_center:.1f}mm)")
            
            # Wait for the specified interval
            time.sleep(args.interval)

    except KeyboardInterrupt:
        print("\nScript terminated by user")
    except serial.SerialException as e:
        print(f"Error: {e}")
        print(f"Make sure the port {args.port} is available and not in use by another application")
    finally:
        # Close serial port if it was opened
        if 'ser' in locals() and ser.is_open:
            ser.close()
            print(f"Serial port {args.port} closed")

if __name__ == "__main__":
    main()
