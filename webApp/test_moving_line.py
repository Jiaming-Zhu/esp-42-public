"""Moving-line telemetry demo. Omit --port for a hardware-free text preview."""
import argparse
import time
from telemetry import GAINS, format_frame


def readings_at(center_mm):
    # Ideal calibrated intensities at 10 mm center-to-center spacing.
    readings = []
    for i, gain in enumerate(GAINS):
        distance = abs(i * 10.0 - center_mm)
        intensity = 1.0 - distance / 8.5 * 0.8 if distance < 8.5 else 0.05
        readings.append(intensity / gain)  # Convert back to simulated raw ADC values.
    return readings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="Sending end of a serial pair; omit to print only")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--interval", type=float, default=0.1)
    parser.add_argument("--cycle-time", type=float, default=10.0)
    args = parser.parse_args()
    if args.interval <= 0 or args.cycle_time <= 0:
        parser.error("--interval and --cycle-time must be positive")
    ser = None
    try:
        if args.port:
            import serial
            ser = serial.Serial(args.port, args.baud, timeout=1)
        started = time.monotonic()
        while True:
            cycle = ((time.monotonic() - started) % args.cycle_time) / args.cycle_time
            center = -10 + cycle * 140 if cycle < 0.5 else 60 - (cycle - 0.5) * 140
            frame = format_frame(readings_at(center))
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
