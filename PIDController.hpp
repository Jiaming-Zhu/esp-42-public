#ifndef PID_CONTROLLER_HPP
#define PID_CONTROLLER_HPP

// Position-form PID: compute() returns an absolute command, not a delta.
// Inputs and gains must be finite; dt is measured in seconds.
class PIDController {
public:
    PIDController(float kp, float ki, float kd,
                  float outputMin = 0.0f, float outputMax = 100.0f);
    void reset();
    float compute(float currentValue, float setpoint, float dt);
    void setGains(float kp, float ki, float kd);
    void setOutputLimits(float minimum, float maximum);
    float getError() const { return error_; }
    float getDt() const { return dt_; }

private:
    float kp_, ki_, kd_, minimum_, maximum_;
    float integral_, previousError_, error_, dt_;
    bool hasPrevious_;
};
#endif
