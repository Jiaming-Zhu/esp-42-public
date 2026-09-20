#include "Motor.hpp"
#include <cmath>

Motor::Motor(DigitalOut &modePin, DigitalOut &directionPin, PwmOut &pwmOut, MotorMode mode)
    : mode_(mode)
    , speed_(0.0f)
    , forward_(true)
    , modePin_(modePin)
    , directionPin_(directionPin)
    , pwmOut_(pwmOut) {
    
    // Initialize PWM frequency (20kHz is typically good for motor control)
    pwmOut_.period_us(50);  // 20kHz = 1/50us
    
    // Initialize pins to default state
    updateHardware();
}

void Motor::setSpeed(float speed) {
    // Constrain speed to valid range (0-100)
    if (!std::isfinite(speed) || speed < 0.0f) {
        speed = 0.0f;
    } else if (speed > 100.0f) {
        speed = 100.0f;
    }
    
    speed_ = speed;
    updateHardware();
}

void Motor::setSignedSpeed(float speed) {
    if (mode_ != Unipolar || !std::isfinite(speed)) {
        setSpeed(0);
        return;
    }
    if (speed != 0 && forward_ != (speed > 0)) {
        // Remove drive before changing direction; retain the original PWM polarity.
        setSpeed(0);
        setDirection(speed > 0);
    }
    setSpeed(std::fabs(speed));
}

float Motor::getSpeed() const {
    return speed_;
}

void Motor::setMode(MotorMode mode) {
    mode_ = mode;
    updateHardware();
}

MotorMode Motor::getMode() const {
    return mode_;
}

void Motor::setDirection(bool forward) {
    forward_ = forward;
    updateHardware();
}

bool Motor::getDirection() const {
    return forward_;
}

void Motor::updateHardware() {
    // Set mode pin based on current mode

    modePin_ = (mode_ == Bipolar) ? 1 : 0;
    
    /*if(mode_ == Bipolar){
        modePin_ = 1;
    } 
    else {
        modePin_ = 0;
    }*/

    // In Unipolar mode, set direction
    if (mode_ == Unipolar) {
        directionPin_ = forward_ ? 0 : 1;
    }
 
    // Update PWM duty cycle (convert percentage to 0-1 range)
    pwmOut_.write((100-speed_) / 100.0f);
}
