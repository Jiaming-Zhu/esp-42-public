/*      _         _   _                    
    / \  _   _| |_| |__   ___  _ __   _ 
   / _ \| | | | __| '_ \ / _ \| '__| (_)
  / ___ \ |_| | |_| | | | (_) | |     _ 
 /_/  _\_\__,_|\__|_| |_|\___/|_|    (_)
     | (_) __ _ _ __ ___ (_)_ __   __ _ 
  _  | | |/ _` | '_ ` _ \| | '_ \ / _` |
 | |_| | | (_| | | | | | | | | | | (_| |
  \___/|_|\__,_|_| |_| |_|_|_| |_|\__, |
                                  |___/ 

 */

/*
 * Dual DC Motor Control System with FSM Implementation
 *
 * This program implements a three-state control system for two DC motors:
 * - STATE1: Direct PWM control using potentiometers
 * - STATE2: PID-based RPM control with potentiometer-set target speeds
 * - STATE3: Debug information display
 *
 * The system uses encoders for speed measurement and displays real-time
 * information on an LCD screen. States can be switched using a push button.
 *
 * Hardware Components:
 * - 2x DC Motors with encoders
 * - 2x Potentiometers for control input
 * - LCD Display (C12832)
 * - Push button for state switching
 */

 #include "C12832.h"
 #include "Motor.hpp"
 #include "PIDController.hpp"
 #include "QEI.h"
 
 // PID controller instances for both motors
 // Kp=0.5, Ki=0.1, Kd=0.05, with output limits 0-100 and minimum duty cycle 11
 PIDController pid1(0.1, 0, 0);
 PIDController pid2(0.1, 0, 0);
 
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
  * The system operates in three distinct states:
  * STATE1: Direct PWM Control
  *         - Potentiometers directly control motor PWM values (0-100%)
  *         - No speed regulation, open-loop control
  * 
  * STATE2: PID Speed Control
  *         - Potentiometers set target speeds in RPM
  *         - PID controllers adjust PWM to maintain target speeds
  *         - Closed-loop control with encoder feedback
  * 
  * STATE3: Debug Information
  *         - Used for displaying debug data and system information
  *         - Motors inactive in this state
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
   AnalogIn pot1(A0); // Controls Motor 1 speed
   AnalogIn pot2(A1); // Controls Motor 2 speed
 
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
   float targetSpeed1 = 0.0f;
   float targetSpeed2 = 0.0f;
 
   float dt = 0.03;
   float rpmFactor = 60 / (1024 * dt); // Convert pulse count to RPM
   float currentSpeed1 = 0;            // Current speed in RPM
   float currentSpeed2 = 0;
   float prevSpeed1 = 0;
   float prevSpeed2 = 0;
   float pwm1 = 0.0f;
   float pwm2 = 0.0f;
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
     case STATE1: // Direct PWM Control
       /* Direct PWM control mode:
        * - Potentiometer values (0-1.0) mapped to PWM duty cycle (0-100%)
        * - No speed regulation, pure open-loop control
        * Display shows:
        * - PWM duty cycle (0-100%)
        * - Measured speed in RPM for both motors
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
 
     case STATE2: // PID Speed Control
       /* Closed-loop RPM control mode:
        * - Potentiometer 1 sets target speed (0-100 RPM)
        * - Potentiometer 2 sets target speed (0-500 RPM)
        * - PID controllers automatically adjust PWM to reach target speeds
        * - Encoder feedback used for speed measurement
        * Display shows:
        * - Target and current speeds
        * - Error values and PWM outputs
        */
       targetSpeed1 = voltage1 * 100.0f; // Scale to 0-100 RPM
       targetSpeed2 = voltage2 * 500.0f;
 
       // Calculate PID outputs
       pwm1 = pid1.compute(currentSpeed1 * 0.3 + prevSpeed1 * 0.7, targetSpeed1,
                           dt);
       float error = pid1.getError();
       float dtValue = pid1.getDt();
       pwm2 = pid2.compute(currentSpeed2 * 0.3 + prevSpeed2 * 0.7, targetSpeed2,
                           dt);
 
       // Apply PID outputs to motors
       motor1.setSpeed(pwm1);
       motor2.setSpeed(pwm2);
 
       // Display Motor 1 information
       lcd.locate(0, 0);
       lcd.printf("T1:%03.0f C1:%03.0f", targetSpeed1, currentSpeed1);
       lcd.locate(0, 10);
       lcd.printf("E1:%+05.1f pwm1:%03.0f", error, pwm1);
       lcd.locate(0,20);
       lcd.printf("pid=0.2*E1(%+03.1f)=%03.0f",error,0.2f*error);
       break;
 
     case STATE3: // Debug Information Display
       /* Debug state for system monitoring:
        * - Displays system debug information
        * - Used for troubleshooting and monitoring
        * - Motors inactive in this state
        */
       lcd.locate(0, 0);
       lcd.printf("needScreenClear%d", needScreenClear);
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
