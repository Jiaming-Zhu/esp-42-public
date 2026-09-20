"""Plot STATE1 speed telemetry. Run with --port COM5 (USB: 115200 baud)."""
import argparse
from collections import deque
import re

SPEED_FRAME = re.compile(r"^T1:(\d+) C1:([-+]?\d+(?:\.\d+)?)$")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--baud", type=int, default=115200)
    args = parser.parse_args()
    import serial
    import matplotlib.pyplot as plt
    from matplotlib.animation import FuncAnimation

    samples, targets, speeds = (deque(maxlen=100) for _ in range(3))
    fig, ax = plt.subplots(figsize=(10, 6))
    target_line, = ax.plot([], [], "b-", label="Target RPM")
    current_line, = ax.plot([], [], "r-", label="Measured RPM")
    ax.set(xlabel="Samples", ylabel="RPM", title="ESP-42 speed telemetry", ylim=(-100, 650))
    ax.grid(True)
    ax.legend()
    buffer = bytearray()
    count = 0
    with serial.Serial(args.port, args.baud, timeout=0) as ser:
        def update(_frame):
            nonlocal count
            # Drain a bounded batch so the plot does not fall behind telemetry.
            buffer.extend(ser.read(min(ser.in_waiting, 8192)))
            while b"\n" in buffer:
                line, _, rest = buffer.partition(b"\n")
                buffer[:] = rest
                match = SPEED_FRAME.fullmatch(line.decode("ascii", errors="replace").strip())
                if match:
                    samples.append(count)
                    targets.append(float(match[1]))
                    speeds.append(float(match[2]))
                    count += 1
            if len(buffer) > 8192:
                buffer.clear()
            target_line.set_data(list(samples), list(targets))
            current_line.set_data(list(samples), list(speeds))
            ax.set_xlim(max(0, count - 100), max(100, count))
            return target_line, current_line

        animation = FuncAnimation(fig, update, interval=50, blit=False, cache_frame_data=False)
        plt.show()
        # Keep the animation alive until the plot window is closed.
        return animation


if __name__ == "__main__":
    main()
