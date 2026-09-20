"""Sensor calibration and telemetry contract shared by the Python simulators."""
import math

GAINS = (1.0, 1.0, 1.0, 2.5, 1.0, 1.0)
THRESHOLD = 0.3


def process_readings(raw):
    if len(raw) != 6:
        raise ValueError("Exactly six sensor readings are required")
    readings = []
    for value, gain in zip(raw, GAINS):
        value *= gain
        readings.append(min(value, 1.0) if math.isfinite(value) and value >= THRESHOLD else 0.0)
    total = sum(readings)
    position = sum(i * value for i, value in enumerate(readings)) / total if total else 2.5
    return readings, position, total > 0


def format_frame(raw):
    readings, position, detected = process_readings(raw)
    values = " ".join(f"{i}:{value:.2f}" for i, value in enumerate(readings))
    return f"{values} Line:{position:.2f} Detected:{int(detected)}\n"
