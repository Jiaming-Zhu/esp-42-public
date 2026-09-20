#ifndef LINE_SENSORS_HPP
#define LINE_SENSORS_HPP
#include "ControlConfig.hpp"
#include <cmath>
#include <cstdio>

struct LineReading {
    float sensors[6];
    float position;
    bool detected;
};

// Position is sensor index 0..5 (left to right); the center is 2.5.
inline LineReading readLine(const float raw[6]) {
    LineReading result = {{0, 0, 0, 0, 0, 0}, 2.5f, false};
    float sum = 0, weighted = 0;
    for (int i = 0; i < 6; ++i) {
        float value = raw[i] * ControlConfig::sensorGains[i];
        if (!std::isfinite(value) || value < ControlConfig::sensorThreshold) value = 0;
        if (value > 1) value = 1;
        result.sensors[i] = value;
        sum += value;
        weighted += i * value;
    }
    result.detected = sum > 0;
    if (result.detected) result.position = weighted / sum;
    return result;
}

inline int formatTelemetry(char* buffer, unsigned size, const LineReading& line) {
    return std::snprintf(buffer, size,
        "0:%.2f 1:%.2f 2:%.2f 3:%.2f 4:%.2f 5:%.2f Line:%.2f Detected:%d\n",
        line.sensors[0], line.sensors[1], line.sensors[2], line.sensors[3],
        line.sensors[4], line.sensors[5], line.position, line.detected ? 1 : 0);
}
#endif
