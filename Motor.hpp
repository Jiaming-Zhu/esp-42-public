#ifndef MOTOR_HPP
#define MOTOR_HPP

#include "mbed.h"


enum MotorMode {
    Bipolar,   
    Unipolar   
};

class Motor {
public:
    /**
     * @param modePin      Digital output pin for controlling the motor mode
     * @param directionPin Digital output pin for controlling the motor direction（only in Unipolar mode）
     * @param pwmOut       PWM output pin to control motor speed
     * @param mode         Initial mode, default is Bipolar
     */
    Motor(DigitalOut &modePin, DigitalOut &directionPin, PwmOut &pwmOut, MotorMode mode = Bipolar);

    /**
     * set motor speed
     * @param speed percentage (0~100)
     */
    void setSpeed(float speed);

    // Signed percentage (-100..100) in Unipolar mode; zero means stopped.
    // setSpeed() remains a magnitude-only interface for existing callers.
    void setSignedSpeed(float speed);

    /**
     * get current motor speed (0~100)
     */
    float getSpeed() const;

    /**
     * set motor mode
     * @param mode Bipolar or Unipolar
     */
    void setMode(MotorMode mode);

    /**
     * get current motor mode
     */
    MotorMode getMode() const;

    /**
     * set motor direction (Only in Unipolar mode)
     * @param forward true for forward, false for reverse
     */
    void setDirection(bool forward);

    /**
     * get current direction
     */
    bool getDirection() const;

private:
    /**
     * update change to the hardware
     */
    void updateHardware();

    MotorMode mode_;        
    float speed_;           
    bool forward_;          

    // Hardware pins
    DigitalOut &modePin_;       
    DigitalOut &directionPin_;  
    PwmOut &pwmOut_;
    // State variables           
};

#endif // MOTOR_HPP
