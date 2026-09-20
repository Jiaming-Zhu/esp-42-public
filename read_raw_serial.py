#!/usr/bin/env python3
"""
STM32 Raw Serial Data Reader

This script reads and displays raw data from an STM32 microcontroller via serial port.
It shows the data in both string and hexadecimal formats without any parsing.

Usage:
1. Install pyserial: pip install pyserial
2. Run the script: python read_raw_serial.py
3. Optional arguments:
   --port COM3      Specify COM port
   --baud 115200      Specify baud rate
   --timeout 1      Specify read timeout in seconds
   --log file.txt   Log data to specified file
   --hex-only       Display only hexadecimal format
   --string-only    Display only string format
   --no-timestamp   Don't display timestamps
   --raw            Show raw bytes in addition to decoded text
   --debug          Enable debug output
   --buffer-size    Maximum buffer size before forcing output
   --data-timeout   Timeout in seconds before processing incomplete data
"""

import serial
import argparse
import time
import sys
from datetime import datetime

def main():
    # Parse command line arguments
    parser = argparse.ArgumentParser(description='STM32 Raw Serial Data Reader')
    parser.add_argument('--port', type=str, default='COM10', help='Serial port to use (default: COM10)')
    parser.add_argument('--baud', type=int, default=115200, help='Baud rate (default: 115200)')
    parser.add_argument('--timeout', type=float, default=1, help='Read timeout in seconds (default: 1)')
    parser.add_argument('--log', type=str, help='Log data to specified file')
    parser.add_argument('--hex-only', action='store_true', help='Display only hexadecimal format')
    parser.add_argument('--string-only', action='store_true', help='Display only string format')
    parser.add_argument('--no-timestamp', action='store_true', help='Don\'t display timestamps')
    parser.add_argument('--filter', type=str, help='Only show data containing this string')
    parser.add_argument('--auto-reconnect', action='store_true', help='Automatically try to reconnect if connection is lost')
    parser.add_argument('--raw', action='store_true', help='Show raw bytes in addition to decoded text')
    parser.add_argument('--debug', action='store_true', help='Enable debug output')
    parser.add_argument('--buffer-size', type=int, default=1024, help='Maximum buffer size before forcing output (default: 1024)')
    parser.add_argument('--data-timeout', type=float, default=0.05, help='Timeout in seconds before processing incomplete data (default: 0.05)')
    parser.add_argument('--bytesize', type=int, choices=[5, 6, 7, 8], default=8, help='Byte size (default: 8)')
    parser.add_argument('--parity', choices=['N', 'E', 'O', 'M', 'S'], default='N', help='Parity (default: N)')
    parser.add_argument('--stopbits', type=float, choices=[1, 1.5, 2], default=1, help='Stop bits (default: 1)')
    parser.add_argument('--xonxoff', action='store_true', help='Enable software flow control')
    parser.add_argument('--rtscts', action='store_true', help='Enable hardware flow control')
    args = parser.parse_args()
    
    # Convert parity string to serial.PARITY_* constants
    parity_map = {
        'N': serial.PARITY_NONE,
        'E': serial.PARITY_EVEN,
        'O': serial.PARITY_ODD,
        'M': serial.PARITY_MARK,
        'S': serial.PARITY_SPACE
    }
    
    # Convert stopbits to serial.STOPBITS_* constants
    stopbits_map = {
        1: serial.STOPBITS_ONE,
        1.5: serial.STOPBITS_ONE_POINT_FIVE,
        2: serial.STOPBITS_TWO
    }
    
    # Open log file if specified
    log_file = None
    if args.log:
        try:
            log_file = open(args.log, 'a')
            log_file.write(f"\n--- Log started at {datetime.now()} ---\n")
        except Exception as e:
            print(f"Error opening log file: {e}")
            sys.exit(1)
    
    # Function to open serial port with all specified parameters
    def open_serial():
        try:
            print(f"Attempting to open {args.port} at {args.baud} baud...")
            serial_port = serial.Serial(
                port=args.port,
                baudrate=args.baud,
                bytesize=args.bytesize,
                parity=parity_map[args.parity],
                stopbits=stopbits_map[args.stopbits],
                timeout=args.timeout,
                xonxoff=args.xonxoff,
                rtscts=args.rtscts
            )
            print(f"Serial port {args.port} opened successfully with settings:")
            print(f"  Baud: {args.baud}, Data bits: {args.bytesize}, Parity: {args.parity}, Stop bits: {args.stopbits}")
            print(f"  Flow control: {'XON/XOFF' if args.xonxoff else 'None'}, {'RTS/CTS' if args.rtscts else 'None'}")
            return serial_port
        except serial.SerialException as e:
            print(f"Error opening serial port: {e}")
            return None
    
    # Initial connection
    ser = open_serial()
    if not ser and not args.auto_reconnect:
        if log_file:
            log_file.close()
        sys.exit(1)
    
    try:
        print("Press Ctrl+C to stop")
        print("-" * 60)
        
        reconnect_delay = 1  # Initial reconnect delay in seconds
        max_reconnect_delay = 30  # Maximum reconnect delay
        
        # Create persistent buffer outside the loop
        buffer = bytearray()
        last_data_time = time.time()
        
        while True:
            current_time = time.time()
            
            # If connection is lost and auto-reconnect is enabled, try to reconnect
            if (not ser or not ser.is_open) and args.auto_reconnect:
                print(f"Connection lost. Attempting to reconnect in {reconnect_delay} seconds...")
                time.sleep(reconnect_delay)
                ser = open_serial()
                
                # Exponential backoff for reconnect attempts
                if not ser:
                    reconnect_delay = min(reconnect_delay * 2, max_reconnect_delay)
                else:
                    reconnect_delay = 1  # Reset delay on successful reconnection
                    # Reset buffer on reconnection
                    buffer = bytearray()
                    last_data_time = current_time
                continue
            
            # If no connection and auto-reconnect is disabled, exit
            if not ser or not ser.is_open:
                print("No connection and auto-reconnect is disabled. Exiting.")
                break
            
            # Read data if available
            try:
                if ser.in_waiting > 0:
                    # Read all available data
                    chunk = ser.read(ser.in_waiting)
                    
                    if chunk:
                        if args.debug:
                            print(f"Debug: Read {len(chunk)} bytes")
                            
                        # Show raw bytes if requested
                        if args.raw:
                            timestamp = "" if args.no_timestamp else f"[{datetime.now().strftime('%H:%M:%S.%f')[:-3]}] "
                            raw_hex = ' '.join([f"{b:02X}" for b in chunk])
                            print(f"{timestamp}Raw: {raw_hex}")
                            
                        # Add to buffer
                        buffer.extend(chunk)
                        last_data_time = current_time
                        
                        if args.debug:
                            print(f"Debug: Buffer size now {len(buffer)} bytes")
                
                # Process buffer if:
                # 1. It contains a newline, or
                # 2. It's larger than the maximum buffer size, or
                # 3. It contains data and we haven't received new data for a while
                process_buffer = False
                
                if b'\n' in buffer:
                    if args.debug:
                        print("Debug: Newline found in buffer")
                    process_buffer = True
                elif len(buffer) >= args.buffer_size:
                    if args.debug:
                        print(f"Debug: Buffer size {len(buffer)} exceeds limit {args.buffer_size}")
                    process_buffer = True
                elif buffer and (current_time - last_data_time) > args.data_timeout:
                    if args.debug:
                        print(f"Debug: Data timeout ({current_time - last_data_time:.3f}s > {args.data_timeout:.3f}s)")
                    process_buffer = True
                
                if process_buffer and buffer:
                    # Skip if filter is set and buffer doesn't contain the filter string
                    skip_buffer = False
                    if args.filter:
                        try:
                            if args.filter not in buffer.decode('utf-8', errors='ignore'):
                                skip_buffer = True
                        except:
                            skip_buffer = True
                    
                    if not skip_buffer:
                        # Get timestamp if enabled
                        timestamp = ""
                        if not args.no_timestamp:
                            timestamp = f"[{datetime.now().strftime('%H:%M:%S.%f')[:-3]}] "
                        
                        # Check for conflicting options
                        if args.hex_only and args.string_only:
                            print("Warning: Both --hex-only and --string-only specified. Showing both formats.")
                            args.hex_only = False
                            args.string_only = False
                        
                        # Display as string if not hex-only mode
                        if not args.hex_only:
                            try:
                                string_data = buffer.decode('utf-8', errors='replace')
                                print(f"{timestamp}String: {string_data}", end='')
                                if log_file:
                                    log_file.write(f"{timestamp}String: {string_data}")
                            except Exception as e:
                                print(f"{timestamp}String: [Error: {e}]")
                                if log_file:
                                    log_file.write(f"{timestamp}String: [Error: {e}]\n")
                        
                        # Display as hexadecimal if not string-only mode
                        if not args.string_only:
                            hex_data = ' '.join([f"{byte:02X}" for byte in buffer])
                            print(f"{timestamp}Hex: {hex_data}")
                            if log_file:
                                log_file.write(f"{timestamp}Hex: {hex_data}\n")
                        
                        # Flush log file to ensure data is written
                        if log_file:
                            log_file.flush()
                    
                    # Clear buffer after processing
                    buffer = bytearray()
            except serial.SerialException as e:
                print(f"Serial error: {e}")
                if ser:
                    ser.close()
                    ser = None
            
            # Small delay to prevent CPU hogging
            time.sleep(0.01)
                
    except KeyboardInterrupt:
        print("\nScript terminated by user")
    finally:
        # Close serial port if it was opened
        if ser and ser.is_open:
            ser.close()
            print(f"Serial port {args.port} closed")
        
        # Close log file if it was opened
        if log_file:
            log_file.write(f"\n--- Log ended at {datetime.now()} ---\n")
            log_file.close()
            print(f"Log file {args.log} closed")

if __name__ == "__main__":
    main()
