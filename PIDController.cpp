/*
 * PID Controller Implementation
 * 
 * This file contains the implementation of the PID controller class methods
 * for precise motor speed control.
 */

 #include "PIDController.hpp"

 PIDController::PIDController(float kp, float ki, float kd, float outputMin, float outputMax) :
     _kp(kp),
     _ki(ki),
     _kd(kd),
     _outputMin(outputMin),
     _outputMax(outputMax),
     _integral(0.0f),
     _previousError(0.0f),
     _currentError(0.0f),
     _dt(0.0f),
     output(0)
 {
 }
 
 void PIDController::reset() {
     _integral = 0.0f;
     _previousError = 0.0f;
     _currentError = 0.0f;
     _dt = 0.0f;
 }
 
 float PIDController::compute(float currentValue, float setpoint, float dt) {
     _dt = dt;
     // Calculate error
     _currentError = setpoint - currentValue;
     
     // Proportional term
     float P = _kp * _currentError;
     
     // Integral term
     _integral += _currentError * _dt;
     float I = _ki * _integral;
     
     // Derivative term
     float derivative = (_currentError - _previousError) / _dt;
     float D = _kd * derivative;
     
     // Save error for next iteration
     _previousError = _currentError;
     
     // Calculate total output
      output += P + I + D;
     
     // Clamp output to limits
     if (output > _outputMax) {
         output = _outputMax;
     } else if (output < _outputMin) {
         output = _outputMin;
     }
     
     return output;
 }
