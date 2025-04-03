
#define L 20.0f
#define D 8.0f

#include "C12832.h"
#include "Motor.hpp"
#include "PIDController.hpp"
#include "QEI.h"
#include "mbed.h"

PIDController speedPID(0.08, 0.04, 0.004, -100.0f, 100.0f);

PIDController steeringPID(5, 0, 0.3, -100.0f, 100.0f);

// Serial communication for debugging output in STATE2
Serial pc(USBTX, USBRX);
Serial ble(PA_11, PA_12);

// Motor 1 pins (First DC motor control)
DigitalOut mode2(A2);
DigitalOut direction2(A4);
PwmOut pwm2(A3);

// Motor 2 pins (Second DC motor control)
DigitalOut mode1(D6); // Mode control - D6
DigitalOut direction1(
    D3); // Direction control - D3 (moved from D4 to free D4 for state button)
PwmOut pwm1(D5); // PWM speed control - D5

enum State { STATE1 = 0, STATE2, STATE3, STATE4, NUM_STATES };

// Current state tracking (volatile as it's modified in an interrupt)
volatile State currentState = STATE1;

// Low-pass filter variables
float filteredSpeed1 = 0;
float filteredSpeed2 = 0;
const float alpha = 0.3; // Filter coefficient (0.0-1.0)

// PID tuning state variables
uint8_t tuningPidSelection = 0; // 0=not selected, 1=speedPID, 2=steeringPID
uint8_t tuningParamStage =
    0; // 0=not started, 1=tuning P, 2=tuning I, 3=tuning D
float tuningP = 0.0f;
float tuningI = 0.0f;
float tuningD = 0.0f;

// Flag to track if screen needs clearing after error state
volatile bool needScreenClear = false;

// Timer for state3 duration control
Timer state3Timer;
bool state3Started = false;

// Push button for state switching
InterruptIn fire(D4); // D4 pin used for state transition button

// Enable pin shared by both motors
DigitalOut enable(PC_9);
DigitalOut sensorEnable(PC_6);
C12832 lcd(D11, D13, D12, D7, D10);
QEI encoder2(PB_14, PB_13, NC, 256, QEI::X4_ENCODING);
QEI encoder1(PA_15, PC_8, NC, 256, QEI::X4_ENCODING);

// Infrared sensors for line detection

AnalogIn sensor6(PC_3);
AnalogIn sensor5(PC_2);
AnalogIn sensor4(PC_0);
AnalogIn sensor3(PC_4);
AnalogIn sensor2(PC_5);
AnalogIn sensor1(PB_1);

AnalogIn *sensors[] = {&sensor1, &sensor2, &sensor3,
                       &sensor4, &sensor5, &sensor6};

void fireISR() {
  currentState = (State)((currentState + 1) % NUM_STATES);
  needScreenClear = true; // Clear screen only on state change
}

int main() {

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

  float dt = 0.03;
  float rpmFactor = 60 / (1024 * dt); // Convert pulse count to RPM
  // float mpsFactor = (3.14159274101257324219 * 0.08) / 60; // Convert RPM to
  // m/s (unused)
  float currentSpeed1 = 0; // Current speed in RPM
  float currentSpeed2 = 0;

  float baseSpeed = 0;
  float steeringCorrection = 0;
  // Start timer for timing operations (unused in current implementation)
  // float state2StartTime = 0;
  // float state2EndTime = 0;
  // STATE2
  //=====================================================
  float init_targetSpeed = 60;
  float targetSpeed = init_targetSpeed; // Scale to appropriate max speed
  Timer timer;
  timer.start();

  // STATE4
  //=======================================================
  int encoder1sum = 0;
  int encoder2sum = 0;
  bool state4FirstEntryflag = true;

  // Setup serial communication for debugging and Bluetooth
  pc.baud(115200); // Set baud rate for USB serial
  ble.baud(9600);  // Set baud rate for Bluetooth serial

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

      // Reset tuning state variables when exiting STATE4
      if (currentState != STATE4) {
        tuningPidSelection = 0;
        tuningParamStage = 0;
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

      int targetSpeed = voltage1 * 600;
      float avgSpeed = (currentSpeed1 + currentSpeed2) / 2;
      baseSpeed += speedPID.compute(avgSpeed, targetSpeed, dt);
      motor1.setSpeed(baseSpeed);
      motor2.setSpeed(baseSpeed);
      pc.printf("T1:%d C1:%.2f\n", targetSpeed, avgSpeed);
      /* pc.printf("targetSpeed:%d\tbaseSpeed:%.2f\tcurrentSpeed1:%03.0f\tcurrentSpeed2:%03.0f\tavg:%03.0f\n",targetSpeed,
                baseSpeed, currentSpeed1, currentSpeed2, avgSpeed); */
      /* lcd.locate(0, 0);
      lcd.printf("PWM1:%03.0f", voltage1 * 100);
      lcd.printf(" Speed1:%03.0f rpm\t", currentSpeed1);
      lcd.locate(0, 10);
      lcd.printf("PWM2:%03.0f", voltage2 * 100);
      lcd.printf(" Speed2:%03.0f rpm\n", currentSpeed2);

      motor1.setSpeed(voltage1 * 100);
      motor2.setSpeed(voltage2 * 100); */

      break;
    }

    case STATE2: { // Line following state
      if (ble.readable()) {
        char ch = ble.getc();
        if (ch == 'T' || ch == 't') {
          currentState = STATE4;
          break;
        }
      }
      // 1. Line position detection using infrared sensors
      enable = 1;
      float sensorData[6];
      float sensorSum = 0;
      float linePosition = 0;
      int weight[6] = {-3, -2, -1, 1, 2, 3}; // Weights for position calculation

      float threshold = 0.3f;
      // Read and process sensor data
      for (int i = 0; i < 6; i++) {
        float value = sensors[i]->read();
        if (i == 3) {
          value /= 0.4f;
          if (value > 1.0f) {
            value = 1.0f;
          }
        }
        sensorData[i] = (value < threshold) ? 0 : value;
        linePosition += sensorData[i] * weight[i];
        sensorSum += sensorData[i];
      }

      // 2. Calculate average speed from both motors
      float avgSpeed = (currentSpeed1 + currentSpeed2) / 2.0f;

      // Calculate normalized line position with zero-division protection
      if (sensorSum > threshold) { // Threshold to determine if line is detected
        linePosition = linePosition / sensorSum;
        targetSpeed = init_targetSpeed;
        pc.printf("###Line Detected###\ttarget:%03.0f\tcurrent:%03.0f\n", targetSpeed,
                  avgSpeed);
      } else {

        linePosition = 0;
        steeringCorrection = 0;
        targetSpeed = targetSpeed * 0.9f < 10.0f
                          ? 0.0f
                          : targetSpeed * 0.9f; // Reduce target speed
        pc.printf("!!!Line Lost!!!\ttarget:%03.0f\tcurrent:%03.0f\n", targetSpeed,
                  avgSpeed);
      }

      // 4. Calculate PID outputs
      // Speed PID: controls overall speed

      float pidAdjust = 0;
      baseSpeed += speedPID.compute(avgSpeed, targetSpeed, dt);

      pidAdjust = steeringPID.compute(linePosition, 0, dt);

      steeringCorrection = pidAdjust;
      // 5. Combine outputs for differential drive
      float leftPWM = baseSpeed - steeringCorrection;
      float rightPWM = baseSpeed + steeringCorrection;

      // Limit PWM values to valid range (0-100)
      leftPWM = leftPWM < -100 ? -100 : (leftPWM > 100 ? 100 : leftPWM);
      rightPWM = rightPWM < -100 ? -100 : (rightPWM > 100 ? 100 : rightPWM);
      // 6. Apply to motors
      motor1.setSpeed(leftPWM);
      motor2.setSpeed(rightPWM);

      break;
    }
    case STATE3: {
      enable = 0;
      float sensorData[6];
      float sensorSum = 0;
      float linePosition = 0;
      int weight[6] = {-3, -2, -1, 1, 2, 3}; // Weights for position calculation

      float threshold = 0.3f;
      for (int i = 0; i < 6; i++) {
        float value = sensors[i]->read();
        
        if (i == 3) {
          value /= 0.4f;
          if (value > 1.0f) {
            value = 1.0f;
          }
        }
        sensorData[i] = (value < threshold) ? 0 : value;
      }

      // Read and process sensor data
      lcd.locate(0, 0);
      lcd.printf("state3: sensor testing");
      for (int i = 0; i < 6; i++) {

        linePosition += sensorData[i] * weight[i];
        sensorSum += sensorData[i];
      }
      if (sensorSum > 0.1f) { // Threshold to determine if line is detected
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
    case STATE4: {
      if (state4FirstEntryflag) {
        encoder1sum = 0;
        encoder2sum = 0;
        state4FirstEntryflag = false;
      }
      encoder1sum += encoder1.getPulses();
      encoder2sum += encoder2.getPulses();
      int avgPulses = (abs(encoder1sum) + abs(encoder2sum)) / 2;
      pc.printf("encoder1sum:%d encoder2sum:%d\n", encoder1sum, encoder2sum);
      motor1.setSpeed(30);
      motor2.setSpeed(-30);

      if (avgPulses >= 1280) {

        motor1.setSpeed(0);
        motor2.setSpeed(0);
        wait(0.5);
        currentState = STATE2;
        state4FirstEntryflag = true;
      }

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
