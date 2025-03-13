"""
STM32 Serial Data Simulator

This script simulates an STM32 microcontroller sending infrared sensor data
through a serial port. It generates random sensor readings and calculates
a weighted average to simulate the white line position.

Usage:
1. Install pyserial: pip install pyserial
2. Run the script: python test_serial_data.py
3. Connect the web application to the specified COM port
"""

import serial
import time
import random
import argparse

def main():
    # Parse command line arguments
    parser = argparse.ArgumentParser(description='STM32 Serial Data Simulator')
    parser.add_argument('--port', type=str, default='COM1', help='Serial port to use (default: COM1)')
    parser.add_argument('--baud', type=int, default=9600, help='Baud rate (default: 9600)')
    parser.add_argument('--interval', type=float, default=0.1, help='Data send interval in seconds (default: 0.1)')
    args = parser.parse_args()

    try:
        # Open serial port
        ser = serial.Serial(args.port, args.baud, timeout=1)
        print(f"Serial port {args.port} opened at {args.baud} baud")
        print("Press Ctrl+C to stop")

        # Weights for calculating line position
        weights = [0, 1, 2, 3, 4, 5]
        weight_sum = sum(weights)

        while True:
            # Generate random sensor readings (0.0 to 1.0)
            sensor_data = [random.random() for _ in range(6)]
            
            # Calculate weighted average to simulate line position
            weighted_sum = sum(sensor_data[i] * weights[i] for i in range(6))
            line_position = weighted_sum / weight_sum
            
            # Format data string
            data_str = " ".join([f"{i}:{sensor_data[i]:.2f}" for i in range(6)])
            data_str += f" Line:{line_position:.2f}"
            
            # Send data
            ser.write((data_str + "\n").encode())
            print(f"Sent: {data_str}")
            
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
