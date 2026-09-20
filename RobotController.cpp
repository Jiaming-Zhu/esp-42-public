#include "RobotController.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

RobotController::RobotController()
    : speedPid_(0.08f, 0.04f, 0.004f, 0, 100),
      steeringPid_(5, 0, 0.3f, -100, 100), rotationFault_(false) {
    enter(STATE1);
}

void RobotController::enter(State state) {
    state_ = state;
    speedPid_.reset();
    speedPid_.setOutputLimits(0, 100);
    steeringPid_.reset();
    target_ = state == STATE2 ? ControlConfig::followRpm : 0;
    leftRpm_ = rightRpm_ = rotationTime_ = settleTime_ = 0;
    leftTotal_ = rightTotal_ = 0;
    settling_ = false;
}

MotorCommand RobotController::update(float dt, float pot, const LineReading& line,
                                    int32_t leftPulses, int32_t rightPulses,
                                    bool nextMode, bool turn) {
    const MotorCommand stopped = {0, 0, false};
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(pot)) {
        enter(STATE3);
        return stopped;
    }
    if (nextMode || (turn && state_ == STATE2)) {
        enter(nextMode ? static_cast<State>((state_ + 1) % NUM_STATES) : STATE4);
        rotationFault_ = false;
        // This sample belongs to the previous mode, not to the new rotation.
        leftPulses = rightPulses = 0;
    }
    const float alpha = 1 - std::pow(1 - ControlConfig::filterAlpha, dt / ControlConfig::period);
    const float rpmFactor = 60 / (ControlConfig::pulsesPerRevolution * dt);
    leftRpm_ += alpha * (leftPulses * rpmFactor - leftRpm_);
    rightRpm_ += alpha * (rightPulses * rpmFactor - rightRpm_);

    if (state_ == STATE3) return stopped;
    if (state_ == STATE4) {
        if (settling_) {
            settleTime_ += dt;
            if (settleTime_ >= ControlConfig::rotationSettle) enter(STATE2);
            return stopped;
        }
        leftTotal_ += leftPulses;
        rightTotal_ += rightPulses;
        rotationTime_ += dt;
        if (std::llabs(leftTotal_) >= ControlConfig::rotationPulses &&
            std::llabs(rightTotal_) >= ControlConfig::rotationPulses) {
            settling_ = true;
            return stopped;
        }
        if (rotationTime_ >= ControlConfig::rotationTimeout) {
            enter(STATE3);
            rotationFault_ = true;
            return stopped;
        }
        return {ControlConfig::rotationPwm, -ControlConfig::rotationPwm, true};
    }

    float steering = 0;
    if (state_ == STATE1) {
        target_ = std::max(0.0f, std::min(1.0f, pot)) * ControlConfig::manualMaxRpm;
    } else if (state_ == STATE2) {
        if (line.detected) {
            target_ = ControlConfig::followRpm;
            steering = steeringPid_.compute(line.position, 2.5f, dt);
        } else {
            target_ *= std::pow(0.9f, dt / ControlConfig::period);
            if (target_ < 10) target_ = 0;
            steeringPid_.reset();
        }
    } else {
        enter(STATE3);
        return stopped;
    }
    if (target_ <= 0) {
        speedPid_.reset();
        steeringPid_.reset();
        return stopped;
    }
    // Reserve PWM headroom for steering before updating the speed integrator.
    speedPid_.setOutputLimits(0, 100 - std::fabs(steering));
    const float base = speedPid_.compute(measuredRpm(), target_, dt);
    return {base - steering, base + steering, true};
}
