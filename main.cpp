/*
 * Dual DC Motor Control System with FSM Implementation
 * 
 * This program controls two DC motors using potentiometers for speed control
 * and implements a Finite State Machine (FSM) for different operating modes.
 * The system uses encoders to measure motor speeds and displays information
 * on an LCD screen.
 *
 * Hardware Components:
 * - 2x DC Motors with encoders
 * - 2x Potentiometers for speed control
 * - LCD Display (C12832)
 * - Push button for state switching
 */

 #include "Motor.hpp"
 #include "C12832.h"
 #include "QEI.h"
 #include "PIDController.hpp"
 
 // PID controller instances for both motors
 // Initial gains: Kp=0.5, Ki=0.2, Kd=0.1
 PIDController pid1(0.5, 0, 0);
 PIDController pid2(0.5, 0, 0);
 
 /* Pin Definitions
  * The system uses various pins for motor control, LCD interface, and encoders.
  * Some pins serve multiple functions in the circuit.
  */
 
 // Motor 1 pins (First DC motor control)
 DigitalOut mode2(A2);
 DigitalOut direction2(A4);
 PwmOut pwm2(A3);
 
 // Motor 2 pins (Second DC motor control)
 DigitalOut mode1(D6);    // Mode control - D6
 DigitalOut direction1(D3);    // Direction control - D3 (moved from D4 to free D4 for state button)
 PwmOut pwm1(D5);   // PWM speed control - D5
 
 /* Finite State Machine (FSM) Implementation
  * The system operates in two states that can be switched using a push button.
  * STATE1: Normal operation - both motors controlled by respective potentiometers
  * STATE2: Empty state - motors stopped (reserved for future functionality)
  */
 enum State {
     STATE1 = 0,  // Original functionality
     STATE2,      // Empty state for future use
     STATE3,
     NUM_STATES
 };
 
 // Current state tracking (volatile as it's modified in an interrupt)
 volatile State currentState = STATE1;
 
 // Flag to track if screen needs clearing after error state
 volatile bool needScreenClear = false;
 
 // Push button for state switching
 InterruptIn fire(D4);    // D4 pin used for state transition button
 
 
 
 /* Hardware Interface Components
  * These objects provide interfaces to various hardware components
  * including the LCD display and motor encoders
  */
 
 // Enable pin shared by both motors
 DigitalOut enable(D12);
 C12832 lcd(D11,D13,D12,D7,D10);
 QEI encoder1(PB_13,PB_14,NC,256,QEI::X4_ENCODING);
 QEI encoder2(PA_15,PB_3,NC,256,QEI::X4_ENCODING);
 /* Interrupt Service Routine (ISR) for state transitions
  * This function is called whenever the fire button is pressed (rising edge)
  * It cycles through the available states using modulo arithmetic
  */
 void fireISR() {
     currentState = (State)((currentState + 1) % NUM_STATES);
     needScreenClear = true;  // Clear screen only on state change
 }
 int main() {
     /* System Initialization
      * Configure hardware components and set initial states
      */
     
     // Configure fire button to trigger on rising edge (button press)
     Timer loopTimer;
     loopTimer.start();
     float prevTime=0;
     float currentTime=0;

     fire.rise(&fireISR);
     // Initialize motor objects with their respective pins
     Motor motor1(mode1, direction1, pwm1);
     Motor motor2(mode2, direction2, pwm2);
     
 
     // Configure motors for Unipolar mode operation
     motor1.setMode(Unipolar);
     motor2.setMode(Unipolar);
     
     // Set initial direction for both motors (true = forward)
     motor1.setDirection(true);  // Note: true = forward (may need to be reversed based on wiring)
     motor2.setDirection(true);
     
     // Initialize motors to stopped state and enable the motor driver
     motor1.setSpeed(0);
     motor2.setSpeed(0);
     enable = 1;
 
 
     // Potentiometer inputs for speed control
     AnalogIn pot1(A0);    // Controls Motor 2 speed
     AnalogIn pot2(A1);    // Controls Motor 1 speed
 
     // Initialize LCD display
     lcd.cls();
     lcd.locate(0, 0);
 
     // Variables for storing sensor readings and calculations
     float voltage1=0;    // Potentiometer 1 reading (0.0 to 1.0)
     float voltage2=0;    // Potentiometer 2 reading (0.0 to 1.0)
     int pulse1=0;        // Encoder 1 pulse count
     int pulse2=0;        // Encoder 2 pulse count
 
     /* Main Program Loop
      * Continuously reads sensors and updates outputs based on current state
      */
     while(1) {
         // Clear screen if coming from error state
         if (needScreenClear) {
             lcd.cls();
             needScreenClear = false;
         }
 
         // Read sensor inputs
         voltage1 = pot1.read();     // Read potentiometer 1 (0.0 to 1.0)
         voltage2 = pot2.read();     // Read potentiometer 2 (0.0 to 1.0)
         pulse1 = -encoder1.getPulses();  // Get motor 1 rotation count (negative due to mounting orientation)
         pulse2 = encoder2.getPulses();   // Get motor 2 rotation count
         
         /* State Machine Implementation
          * Each state has its own display format and motor control logic
          */
         // Variables for PID control
         float targetSpeed1 = 0.0f;
         float targetSpeed2 = 0.0f;

         float dt = 0.03;
         float rpmFactor = 60/(1024*dt);
         float currentSpeed1 = (float)pulse1 * rpmFactor;  // Current speed in RPM
         float currentSpeed2 = (float)pulse2 * rpmFactor;
         float pwm1 = 0.0f;
         float pwm2 = 0.0f;
 
         switch(currentState) {
             case STATE1:  // Normal operation state
                 /* Display motor information on LCD:
                  * Line 1: Motor 1 PWM duty cycle and calculated speed
                  * Line 2: Motor 2 PWM duty cycle and calculated speed
                  */
                 lcd.locate(0, 0);
                 lcd.printf("PWM1: %03.0f", voltage1 * 100);  
                 lcd.printf(" Speed1: %03.0f rpm", currentSpeed1);  
                 lcd.locate(0, 10);
                 lcd.printf("PWM2: %03.0f", voltage2 * 100);  
                 lcd.printf(" Speed2: %03.0f rpm", currentSpeed2);  
                 lcd.locate(0, 20);
                 lcd.printf(" dt:%.3f s pulse1:%d pulse2%5d", dt, pulse1, pulse2);
 
                 motor1.setSpeed(voltage1*100);
                 motor2.setSpeed(voltage2*100);
                 break;
                 
             case STATE2:  // PID Control state
                 /* This state implements PID speed control for both motors
                  * - Potentiometers set target speeds (0-100 RPM)
                  * - PID controllers calculate PWM values to reach target speeds
                  * - Display shows target and actual speeds
                  */
                 targetSpeed1 = voltage1 * 100.0f;  // Scale to 0-100 RPM
                 targetSpeed2 = voltage2 * 100.0f;
                 
                 // Calculate PID outputs (timing handled internally by PID controller)
                 pwm1 = pid1.compute(currentSpeed1, targetSpeed1, dt);
                 float error = pid1.getError();
                 float dtValue = pid1.getDt();    
                 pwm2 = pid2.compute(currentSpeed2, targetSpeed2, dt);
                 
                 // Apply PID outputs to motors
                 motor1.setSpeed(pwm1);
                 motor2.setSpeed(pwm2);
                 
                 // Display Motor 1 information
                 lcd.locate(0, 0);
                 lcd.printf("T1:%3.0f C1:%3.0f", targetSpeed1, currentSpeed1);
                 lcd.locate(0, 10);
                 lcd.printf("E1:%3.1f dt1:%.3f s", error, dt);
                 break;
                 
             case STATE3:
                 lcd.locate(0, 0);
                 lcd.printf("pot1(A0):%.2f Sm1:%03.0f",pot1.read(),currentSpeed1);
                 lcd.locate(0, 15);
                 lcd.printf("pot2(A1):%.2f Sm2:%03.0f",pot2.read(),currentSpeed2);
                 break;
             default:  // Handle any unexpected states
                 /* If we somehow enter an invalid state:
                  * - Display error message
                  * - Stop motors for safety
                  * - Reset to STATE1
                  */
                 lcd.locate(0, 0);
                 lcd.printf("Error: Invalid State");
                 motor1.setSpeed(0);
                 motor2.setSpeed(0);
                 currentState = STATE1;
                 // Reset PID controllers when returning to STATE1
                 pid1.reset();
                 pid2.reset();
                 needScreenClear = true;  // Set flag to clear screen on next loop
                 break;
         }
         
         // Reset encoder counts for next measurement
         encoder1.reset();
         encoder2.reset();
         
         // Delay to control update rate (0.03 seconds)
         wait(dt);    
     }
 }
