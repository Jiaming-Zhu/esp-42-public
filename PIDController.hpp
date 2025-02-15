/*
 * PID Controller Class
 * 
 * This class implements a PID (Proportional-Integral-Derivative) controller
 * for precise control of motor speed. It takes the current speed (RPM),
 * target speed (RPM), and time interval as inputs and outputs a PWM value.
 */

 #ifndef PID_CONTROLLER_H
 #define PID_CONTROLLER_H
 
 #include "mbed.h"
 
 class PIDController {
 public:
     /* Constructor
      * @param kp - Proportional gain
      * @param ki - Integral gain
      * @param kd - Derivative gain
      * @param outputMin - Minimum output value (0 for PWM)
      * @param outputMax - Maximum output value (100 for PWM)
      */
     PIDController(float kp, float ki, float kd, float outputMin = 0.0f, float outputMax = 100.0f);
     
     /* Reset the controller's internal state
      * Call this when switching control modes or restarting control
      */
     void reset();
     
     /* Calculate PID output value
      * @param currentValue - Current measured value (RPM)
      * @param setpoint - Desired target value (RPM)
      * @param dt - Time interval since last computation
      * @return - Control output (PWM duty cycle 0-100)
      */
     float compute(float currentValue, float setpoint, float dt);
     
     /* Update controller gains
      * @param kp - New proportional gain
      * @param ki - New integral gain
      * @param kd - New derivative gain
      */
     void setGains(float kp, float ki, float kd);
 
 private:
     float _kp;            // Proportional gain
     float _ki;            // Integral gain
     float _kd;            // Derivative gain
     float _outputMin;     // Minimum output value
     float _outputMax;     // Maximum output value
     float _integral;      // Integral term accumulator
     float _previousError; // Previous error for derivative calculation
     float _currentError; // Current error value
     float _dt;          // Current time interval
     float output;
 
 public:
     // Getter methods for error and dt
     float getError() const { return _currentError; }
     float getDt() const { return _dt; }
 };
 
 #endif // PID_CONTROLLER_H
 