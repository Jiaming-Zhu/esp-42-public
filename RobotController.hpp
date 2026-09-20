#ifndef ROBOT_CONTROLLER_HPP
#define ROBOT_CONTROLLER_HPP
#include "LineSensors.hpp"
#include "PIDController.hpp"
#include <cstdint>

enum State { STATE1, STATE2, STATE3, STATE4, NUM_STATES };

struct MotorCommand {
    float left, right;
    bool enabled;
};

// Cumulative encoder subtraction, including a single 32-bit wrap.
inline int32_t pulseDelta(int current, int previous) {
    const uint32_t delta = static_cast<uint32_t>(current) - static_cast<uint32_t>(previous);
    return delta <= INT32_MAX ? static_cast<int32_t>(delta)
                             : -static_cast<int32_t>(~delta) - 1;
}

class RobotController {
public:
    RobotController();
    MotorCommand update(float dt, float pot, const LineReading& line,
                        int32_t leftPulses, int32_t rightPulses,
                        bool nextMode = false, bool turn = false);
    State state() const { return state_; }
    float targetRpm() const { return target_; }
    float measuredRpm() const { return (leftRpm_ + rightRpm_) / 2; }
    bool rotationFault() const { return rotationFault_; }

private:
    void enter(State state);
    State state_;
    PIDController speedPid_, steeringPid_;
    float target_, leftRpm_, rightRpm_, rotationTime_, settleTime_;
    int64_t leftTotal_, rightTotal_;
    bool settling_, rotationFault_;
};
#endif
