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
 #include "mbed.h"
 
 // PID controller instances for both motors
 // PID controller for speed control (average of both motors)
 PIDController speedPID(0.09, 0.07, 0.001, -100.0f, 100.0f);
 
 // PID controller for steering (line position error)
 PIDController steeringPID(10, 0, 0, -100.0f, 100.0f);
 
 // Serial communication for debugging output in STATE2
 Serial pc(USBTX, USBRX);
 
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
  * potentiometers STATE2: Line following mode - uses dual PID control system:
  *         - Speed PID controls the average speed of both motors
  *         - Steering PID adjusts the difference between left and right motors
  *           based on line position detected by infrared sensors
  */
 enum State { STATE1 = 0, STATE2, STATE3, NUM_STATES };
 
 // Current state tracking (volatile as it's modified in an interrupt)
 volatile State currentState = STATE1;
 
 // Global variables for STATE4
 volatile bool isState4FirstEntry = true;
 volatile int cumulative_pulses_q1 = 0;
 volatile int cumulative_pulses_q2 = 0;
 volatile int lengths = 0;
 volatile bool turn = false;
 volatile bool stopping = false;
 
 // Low-pass filter variables
 float filteredSpeed1 = 0;
 float filteredSpeed2 = 0;
 const float alpha = 0.2; // Filter coefficient (0.0-1.0)
 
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
 DigitalOut enable(PC_9);
 DigitalOut sensorEnable(PC_6);
 C12832 lcd(D11, D13, D12, D7, D10);
 QEI encoder2(PB_14, PB_13, NC, 256, QEI::X4_ENCODING);
 QEI encoder1(PA_15, PC_8, NC, 256, QEI::X4_ENCODING);
 
 // Infrared sensors for line detection
 AnalogIn sensor1(PC_3);
 AnalogIn sensor2(PC_2);
 AnalogIn sensor3(PC_0);
 AnalogIn sensor4(PC_4);
 AnalogIn sensor5(PC_5);
 AnalogIn sensor6(PB_1);
 AnalogIn *sensors[] = {&sensor1, &sensor2, &sensor3,
                        &sensor4, &sensor5, &sensor6};
 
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
   wait(0.5);
   enable = 1;
   sensorEnable = 1;
 
   // Potentiometer inputs for speed control
   AnalogIn pot1(A0); // Controls Motor 2 speed
   AnalogIn pot2(A1); // Controls Motor 1 speed
 
   // Variables for storing sensor readings and calculations
   float voltage1 = 0; // Potentiometer 1 reading (0.0 to 1.0)
   float voltage2 = 0; // Potentiometer 2 reading (0.0 to 1.0)
   int pulse1 = 0;     // Current encoder 1 pulse count
   int pulse2 = 0;     // Current encoder 2 pulse count
 
 
 
 
   float dt = 0.05;
   float rpmFactor = 60 / (1024 * dt); // Convert pulse count to RPM
   float mpsFactor = (3.14159274101257324219 * 0.08) / 60; // Convert RPM to m/s
   float currentSpeed1 = 0; // Current speed in RPM
   float currentSpeed2 = 0;
 
 
 
     float baseSpeed=0;
     float steeringCorrection=0;
   // Start timer for timing operations
   Timer timer;
   timer.start();
 
   // Setup serial communication for debugging
   pc.baud(9600); // Set baud rate
 
   /* Main Program Loop
    * Continuously reads sensors and updates outputs based on current state
    */
   while (1) {
     // Clear screen if coming from error state
     if (needScreenClear) {
       lcd.cls();
       needScreenClear = false;
 
       // Reset PID controllers when changing states
       if (currentState == STATE2) {
         speedPID.reset();
         steeringPID.reset();
       }
     }
 
     // Read sensor inputs
     voltage1 = pot1.read();         // Read potentiometer 1 (0.0 to 1.0)
     voltage2 = pot2.read();         // Read potentiometer 2 (0.0 to 1.0)
     pulse1 = -encoder1.getPulses(); // Get motor 1 rotation count (negative due
                                     // to mounting orientation)
     pulse2 = encoder2.getPulses();  // Get motor 2 rotation count
 
 
 
 
     // Calculate raw speeds based on pulse count differences
     float rawSpeed1 = pulse1 * rpmFactor;
     float rawSpeed2 = pulse2 * rpmFactor;
     
     // Apply low-pass filter
     filteredSpeed1 = alpha * rawSpeed1 + (1 - alpha) * filteredSpeed1;
     filteredSpeed2 = alpha * rawSpeed2 + (1 - alpha) * filteredSpeed2;
     
     // Use filtered speeds
     currentSpeed1 = filteredSpeed1;
     currentSpeed2 = filteredSpeed2;
 
     // State machine implementation
     switch (currentState) {
     case STATE1: { // Normal operation state
                    /* Display motor information on LCD:
                     * Line 1: Motor 1 PWM duty cycle and calculated speed
                     * Line 2: Motor 2 PWM duty cycle and calculated speed
                     */
       enable = 1;
       lcd.locate(0, 0);
       lcd.printf("PWM1:%03.0f", voltage1 * 100);
       lcd.printf(" Speed1:%03.0f rpm\t", currentSpeed1);
       lcd.locate(0, 10);
       lcd.printf("PWM2:%03.0f", voltage2 * 100);
       lcd.printf(" Speed2:%03.0f rpm\n", currentSpeed2);
 
       motor1.setSpeed(voltage1 * 100);
       motor2.setSpeed(voltage2 * 100);
       break;
     }
 
     case STATE2: { // Line following state
       // 1. Line position detection using infrared sensors
       enable = 1;
       float sensorData[6];
       float sensorSum = 0;
       float linePosition = 0;
       int weight[6] = {-3, -2, -1, 1, 2, 3}; // Weights for position calculation
 
       // Read and process sensor data
       for (int i = 0; i < 6; i++) {
         // Special scaling for sensor 3 (if needed)
         if (i == 2) {
           sensorData[i] =
               sensors[i]->read() / 0.4 > 1 ? 1 : (sensors[i]->read() / 0.4);
         } else {
           sensorData[i] = sensors[i]->read();
         }
         linePosition += sensorData[i] * weight[i];
         sensorSum += sensorData[i];
       }
 
       // 2. Calculate average speed from both motors
       float avgSpeed = (currentSpeed1 + currentSpeed2) / 2.0f;
 
       // 3. Set target speed based on potentiometer (or use a fixed value)
       float targetSpeed = 200; // Scale to appropriate max speed
 
       // Calculate normalized line position with zero-division protection
       if (sensorSum > 2) { // Threshold to determine if line is detected
         linePosition = linePosition / sensorSum;
         targetSpeed=200;
       } else {
         // Fallback strategy when line is not detected
         // Keep the last valid position value (don't update linePosition)
         // Or use a default strategy like continuing straight
        
 
         // Option: gradually reduce speed when line is lost
         pc.printf("Line lost:%.2f*0.8=%.2f",targetSpeed,targetSpeed*0.8);
         targetSpeed = targetSpeed * 0.8; // Reduce target speed
       }
 
       // 4. Calculate PID outputs
       // Speed PID: controls overall speed
       pc.printf("targetSpeed:%.2f ",targetSpeed);
       pc.printf("Vpid:%.2f ",speedPID.compute(avgSpeed, targetSpeed, dt));
       pc.printf("\tcurrentSpeed:%.2f ",avgSpeed);
       pc.printf("\tLine:%.2f ",linePosition);
       baseSpeed += speedPID.compute(avgSpeed, targetSpeed, dt);
 
       // Steering PID: corrects position error (target position is 0)
       
       steeringCorrection += steeringPID.compute(linePosition, 0, dt);
       // 5. Combine outputs for differential drive
       float leftPWM = baseSpeed - steeringCorrection;
       float rightPWM = baseSpeed + steeringCorrection;
 
       // Limit PWM values to valid range (0-100)
       leftPWM = leftPWM < 0 ? 0 : (leftPWM > 100 ? 100 : leftPWM);
       rightPWM = rightPWM < 0 ? 0 : (rightPWM > 100 ? 100 : rightPWM);
 
       // 6. Apply to motors
       motor1.setSpeed(leftPWM);
       motor2.setSpeed(rightPWM);
       pc.printf("\tLpwm:%.2f-(%.2f)=%.2f ",baseSpeed,steeringCorrection,leftPWM);
       pc.printf("\tRpwm:%.2f+(%.2f)=%.2f\n",baseSpeed,steeringCorrection,rightPWM);
       break;
     }
     case STATE3: {
       enable = 0;
       float sensorData[6];
       float sensorSum = 0;
       float linePosition = 0;
       int weight[6] = {-3, -2, -1, 1, 2, 3}; // Weights for position calculation
 
       sensorData[0] = sensor1.read();
       sensorData[1] = sensor2.read();
       sensorData[2] = sensor3.read() / 0.4 > 1 ? 1 : (sensor3.read() / 0.4);
       sensorData[3] = sensor4.read();
       sensorData[4] = sensor5.read();
       sensorData[5] = sensor6.read();
       // Read and process sensor data
       lcd.locate(0, 0);
       lcd.printf("state3: sensor testing");
       for (int i = 0; i < 6; i++) {
 
         linePosition += sensorData[i] * weight[i];
         sensorSum += sensorData[i];
       }
       if (sensorSum > 0.1) { // Threshold to determine if line is detected
         linePosition = linePosition / sensorSum;
       } else {
         linePosition = 0;
       }
       for (int i = 0; i < 6; i++) {
         pc.printf("%d:%.2f ", i, sensorData[i]);
       }
       pc.printf("Line:%.2f\n", linePosition);
       wait(0.1);
       break;
     }
 
     default: { // Handle any unexpected states
       /* If we somehow enter an invalid state:
        * - Display error message
        * - Stop motors for safety
        * - Reset to STATE1
        */
       lcd.printf("Error: Invalid State");
       motor1.setSpeed(0);
       motor2.setSpeed(0);
       currentState = STATE1;
       // Reset PID controllers when returning to STATE1
       speedPID.reset();
       steeringPID.reset();
       needScreenClear = true; // Set flag to clear screen on next loop
       break;
     }
     }
 
     // Reset encoders for next iteration
     encoder1.reset();
     encoder2.reset();
 
     // Delay to control update rate
     wait_us(dt * 1000000);
   }
 }
