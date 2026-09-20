#include "PIDController.hpp"
#include <algorithm>
#include <cmath>

PIDController::PIDController(float kp, float ki, float kd, float minimum, float maximum)
    : kp_(kp), ki_(ki), kd_(kd), minimum_(minimum), maximum_(maximum) {
    reset();
}

void PIDController::reset() {
    integral_ = previousError_ = error_ = dt_ = 0;
    hasPrevious_ = false;
}

void PIDController::setOutputLimits(float minimum, float maximum) {
    minimum_ = minimum;
    maximum_ = maximum;
    // Integral is stored in output units, including ki.
    integral_ = std::max(minimum_, std::min(maximum_, integral_));
}

float PIDController::compute(float currentValue, float setpoint, float dt) {
    if (!std::isfinite(currentValue) || !std::isfinite(setpoint) ||
        !std::isfinite(dt) || dt <= 0 || !std::isfinite(kp_) ||
        !std::isfinite(ki_) || !std::isfinite(kd_) ||
        !std::isfinite(minimum_) || !std::isfinite(maximum_) || minimum_ > maximum_) {
        reset();
        return 0;
    }
    dt_ = dt;
    error_ = setpoint - currentValue;
    const float p = kp_ * error_;
    const float d = hasPrevious_ ? kd_ * (error_ - previousError_) / dt : 0;
    const float increment = ki_ * error_ * dt;
    const float candidate = integral_ + increment;
    const float proposed = p + candidate + d;
    // Integrate within actuator limits or while unwinding saturation.
    if ((proposed >= minimum_ && proposed <= maximum_) ||
        (proposed > maximum_ && increment < 0) ||
        (proposed < minimum_ && increment > 0)) {
        integral_ = std::max(minimum_, std::min(maximum_, candidate));
    }
    previousError_ = error_;
    hasPrevious_ = true;
    return std::max(minimum_, std::min(maximum_, p + integral_ + d));
}

void PIDController::setGains(float kp, float ki, float kd) {
    kp_ = kp;
    ki_ = ki;
    kd_ = kd;
    reset();
}
