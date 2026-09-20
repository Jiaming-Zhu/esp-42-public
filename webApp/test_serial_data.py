"""Random raw ADC simulator; this is a demo, not a regression test."""
import argparse
import random
import time
from telemetry import format_frame


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Sending end of a serial pair; omit to print only")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--interval", type=float, default=0.1)
    args = parser.parse_args()
    if args.interval <= 0:
        parser.error("--interval must be positive")
    ser = None
    try:
        if args.port:
            import serial
            ser = serial.Serial(args.port, args.baud, timeout=1)
        while True:
            frame = format_frame([random.random() for _ in range(6)])
            if ser:
                ser.write(frame.encode("ascii"))
            print(frame, end="", flush=True)
            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    finally:
        if ser:
            ser.close()


if __name__ == "__main__":
    main()
