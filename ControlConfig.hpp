#ifndef CONTROL_CONFIG_HPP
#define CONTROL_CONFIG_HPP
namespace ControlConfig {
const float period = 0.03f;
const float telemetryPeriod = 0.1f;
const float buttonDebounce = 0.15f;
const float pulsesPerRevolution = 1024.0f; // 256 PPR with X4 decoding
const float filterAlpha = 0.3f; // At the nominal 30 ms sample interval
const float manualMaxRpm = 600.0f;
const float followRpm = 60.0f;
const float sensorThreshold = 0.3f;
// Retain the original sensor-4 correction; recalibrate on replacement hardware.
const float sensorGains[6] = {1, 1, 1, 2.5f, 1, 1};
const int rotationPulses = 1280; // Per wheel, not a verified turn angle
const float rotationPwm = 30.0f;
const float rotationTimeout = 10.0f;
const float rotationSettle = 0.5f;
}
#endif
