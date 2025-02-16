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

 #include "C12832.h"
 #include "Motor.hpp"
 #include "PIDController.hpp"
 #include "QEI.h"
 
 // PID controller instances for both motors
 // Kp=0.5, Ki=0.1, Kd=0.05, with output limits 0-100 and minimum duty cycle 11
 PIDController pid1(0.06, 0.08, 0.0001);
 PIDController pid2(0.06, 0.08, 0.0001);
 Serial pc(USBTX, NC);
 /* Pin Definitions
  * The system uses various pins for motor control, LCD interface, and encoders.
  * Some pins serve multiple functions in the circuit.
  */
 
 // Motor 1 pins (First DC motor control)
 DigitalOut mode2(A2);
 DigitalOut direction2(A4);
 PwmOut pwm2(A3);
 
 // Motor 2 pins (Second DC motor control)
 DigitalOut mode1(D6); // Mode control - D6
 DigitalOut direction1(
     D3); // Direction control - D3 (moved from D4 to free D4 for state button)
 PwmOut pwm1(D5); // PWM speed control - D5
 
 /* Finite State Machine (FSM) Implementation
  * The system operates in two states that can be switched using a push button.
  * STATE1: Normal operation - both motors controlled by respective
  * potentiometers STATE2: Empty state - motors stopped (reserved for future
  * functionality)
  */
 enum State {
   STATE1 = 0, // Original functionality
   STATE2,     // Empty state for future use
   STATE3,
   NUM_STATES
 };
 
 // Current state tracking (volatile as it's modified in an interrupt)
 volatile State currentState = STATE1;
 
 // Flag to track if screen needs clearing after error state
 volatile bool needScreenClear = false;
 
 // Timer for state3 duration control
 Timer state3Timer;
 bool state3Started = false;
 
 // Push button for state switching
 InterruptIn fire(D4); // D4 pin used for state transition button
 
 /* Hardware Interface Components
  * These objects provide interfaces to various hardware components
  * including the LCD display and motor encoders
  */
 
 // Enable pin shared by both motors
 DigitalOut enable(D12);
 C12832 lcd(D11, D13, D12, D7, D10);
 QEI encoder1(PB_13, PB_14, NC, 256, QEI::X4_ENCODING);
 QEI encoder2(PA_15, PB_3, NC, 256, QEI::X4_ENCODING);
 /* Interrupt Service Routine (ISR) for state transitions
  * This function is called whenever the fire button is pressed (rising edge)
  * It cycles through the available states using modulo arithmetic
  */
 void fireISR() {
   currentState = (State)((currentState + 1) % NUM_STATES);
   needScreenClear = true; // Clear screen only on state change
 }
 int main() {
   /* System Initialization
    * Configure hardware components and set initial states
    */
 
   // Configure fire button to trigger on rising edge (button press)
   fire.rise(&fireISR);
   // Initialize motor objects with their respective pins
   Motor motor1(mode1, direction1, pwm1);
   Motor motor2(mode2, direction2, pwm2);
 
   // Configure motors for Unipolar mode operation
   motor1.setMode(Unipolar);
   motor2.setMode(Unipolar);
 
   // Set initial direction for both motors (true = forward)
   motor1.setDirection(
       true); // Note: true = forward (may need to be reversed based on wiring)
   motor2.setDirection(true);
 
   // Initialize motors to stopped state and enable the motor driver
   motor1.setSpeed(0);
   motor2.setSpeed(0);
   enable = 1;
 
   // Potentiometer inputs for speed control
   AnalogIn pot1(A0); // Controls Motor 2 speed
   AnalogIn pot2(A1); // Controls Motor 1 speed
 
   // Initialize LCD display
   lcd.cls();
   lcd.locate(0, 0);
 
   // Variables for storing sensor readings and calculations
   float voltage1 = 0; // Potentiometer 1 reading (0.0 to 1.0)
   float voltage2 = 0; // Potentiometer 2 reading (0.0 to 1.0)
   int pulse1 = 0;     // Current encoder 1 pulse count
   int pulse2 = 0;     // Current encoder 2 pulse count
   int lastPulse1 = 0; // Last encoder 1 pulse count
   int lastPulse2 = 0; // Last encoder 2 pulse count
                       // Variables for PID control
   int targetSpeed1 = 0;
   int targetSpeed2 = 0;
 
   float dt = 0.05;
   float rpmFactor = 60 / (1024 * dt); // Convert pulse count to RPM
   float currentSpeed1 = 0;            // Current speed in RPM
   float currentSpeed2 = 0;
   float prevSpeed1 = 0;
   float prevSpeed2 = 0;
   float pwm1 = 0.0f;
   float pwm2 = 0.0f;
   float state2StartTime = 0;
   float state2EndTime = 0;
   Timer timer;
   timer.start();
   /* Main Program Loop
    * Continuously reads sensors and updates outputs based on current state
    */
   while (1) {
     // Clear screen if coming from error state
     if (needScreenClear) {
       lcd.cls();
       needScreenClear = false;
       // Reset encoder counts for next measurement
     }
 
     // Read sensor inputs
     voltage1 = pot1.read();         // Read potentiometer 1 (0.0 to 1.0)
     voltage2 = pot2.read();         // Read potentiometer 2 (0.0 to 1.0)
     pulse1 = -encoder1.getPulses(); // Get motor 1 rotation count (negative due
                                     // to mounting orientation)
     pulse2 = encoder2.getPulses();  // Get motor 2 rotation count
 
     /* State Machine Implementation
      * Each state has its own display format and motor control logic
      */
     // Save previous speed values for filtering
     prevSpeed1 = currentSpeed1;
     prevSpeed2 = currentSpeed2;
 
     // Calculate speeds based on pulse count differences
     currentSpeed1 = pulse1 * rpmFactor; // Current speed in RPM
     currentSpeed2 = pulse2 * rpmFactor;
 
     // Save current pulse counts for next iteration
 
     switch (currentState) {
     case STATE1: // Normal operation state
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
       lcd.printf("needScreenClear:%d", needScreenClear);
       // lcd.locate(0,25);
       // lcd.printf("%d",pulse1-lastPulse1);
 
       motor1.setSpeed(voltage1 * 100);
       motor2.setSpeed(voltage2 * 100);
       break;
 
     case STATE2: // PID Control state
                  /* This state implements PID speed control for both motors
                   * - Potentiometers set target speeds (0-100 RPM)
                   * - PID controllers calculate PWM values to reach target speeds
                   * - Display shows target and actual speeds
                   */
       float loopTime = state2EndTime - state2StartTime;
       state2StartTime = timer.read();
 
       targetSpeed1 = voltage1 * 500.0f; // Scale to 0-100 RPM
       targetSpeed2 = voltage2 * 500.0f;
 
       // Calculate PID outputs
       pwm1 = pid1.compute(currentSpeed1 * 0.3 + prevSpeed1 * 0.7, targetSpeed1,
                           loopTime);
       pwm2 = pid2.compute(currentSpeed2 * 0.3 + prevSpeed2 * 0.7, targetSpeed2,
                           loopTime);
 
       // Apply PID outputs to motors
       motor1.setSpeed(pwm1);
       motor2.setSpeed(pwm2);
 
       // Display Motor 1 information
       /* lcd.locate(0, 0);
       lcd.printf("T1:%d C1:%03.2f", targetSpeed1, currentSpeed1);
       lcd.locate(0, 10);
       lcd.printf("T2:%d C2:%03.2f", targetSpeed2, currentSpeed2);
       lcd.locate(0, 20);
       lcd.printf("pwm1:%03.0f pwm2:%03.0f", pwm1, pwm2); */
       pc.printf("T1:%d C1:%03.2f ", targetSpeed1, currentSpeed1);
       pc.printf("loopTime: %f\n",loopTime);
       /* lcd.printf("E1:%+05.1f pwm1:%03.0f", error, pwm1);
       lcd.locate(0,20);
       lcd.printf("pid=0.2*E1(%+03.1f)=%03.0f",error,0.2f*error); */
       state2EndTime = timer.read();
       break;
 
     case STATE3:
       if (!state3Started) {
         state3Timer.reset();
         state3Timer.start();
         state3Started = true;
       }
 
       pwm1 = pid1.compute(currentSpeed1 * 0.3 + prevSpeed1 * 0.7, 100, dt);
       pwm1 = pid1.compute(currentSpeed1 * 0.3 + prevSpeed1 * 0.7, 100, dt);
       motor1.setSpeed(pwm1);
       motor2.setSpeed(pwm2);
 
       // Display remaining time
       lcd.locate(0, 0);
       lcd.printf("Time: %.1fs", state3Timer.read());
 
       // Check if 1.2 seconds have elapsed
       if (state3Timer.read() >= 1.2f) {
         currentState = STATE1;
         state3Started = false;
         state3Timer.stop();
         needScreenClear = true;
       }
       break;
     default: // Handle any unexpected states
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
       needScreenClear = true; // Set flag to clear screen on next loop
       break;
     }
     encoder1.reset();
     encoder2.reset();
     // Delay to control update rate (0.03 seconds)
     wait(dt);
   }
 }
 