#include "mbed.h"
#include "C12832.h"
#include "QEI.h"
#include "Motor.hpp"
#include "RobotController.hpp"

Serial pc(USBTX, USBRX);
Serial ble(PA_11, PA_12);
DigitalOut mode1(D6), direction1(D3), mode2(A2), direction2(A4);
PwmOut pwm1(D5), pwm2(A3);
DigitalOut enable(PC_9), sensorEnable(PC_6);
InterruptIn fire(D4);
C12832 lcd(D11, D13, D12, D7, D10);
QEI encoder1(PA_15, PC_8, NC, 256, QEI::X4_ENCODING);
QEI encoder2(PB_14, PB_13, NC, 256, QEI::X4_ENCODING);
AnalogIn pot(A0);
AnalogIn sensor1(PB_1), sensor2(PC_5), sensor3(PC_4);
AnalogIn sensor4(PC_0), sensor5(PC_2), sensor6(PC_3);
AnalogIn* sensors[] = {&sensor1, &sensor2, &sensor3, &sensor4, &sensor5, &sensor6};

volatile bool buttonPending = false;
void fireISR() { buttonPending = true; }

int main() {
    enable = 0;
    Motor motor1(mode1, direction1, pwm1, Unipolar);
    Motor motor2(mode2, direction2, pwm2, Unipolar);
    motor1.setSignedSpeed(0);
    motor2.setSignedSpeed(0);
    sensorEnable = 1;
    pc.baud(115200);
    ble.baud(9600);
    fire.rise(&fireISR);

    RobotController controller;
    Timer clock;
    clock.start();
    uint32_t previousTime = static_cast<uint32_t>(clock.read_us());
    int previousLeft = encoder1.getPulses();
    int previousRight = encoder2.getPulses();
    float sinceButton = ControlConfig::buttonDebounce;
    float sinceTelemetry = 0;
    State displayedState = NUM_STATES;
    wait_us(static_cast<int>(ControlConfig::period * 1000000));

    while (true) {
        const uint32_t start = static_cast<uint32_t>(clock.read_us());
        const float dt = static_cast<uint32_t>(start - previousTime) / 1000000.0f;
        previousTime = start;
        const int leftCount = encoder1.getPulses();
        const int rightCount = encoder2.getPulses();
        // Reverse subtraction accounts for motor 1's mounting orientation.
        const int32_t leftPulses = pulseDelta(previousLeft, leftCount);
        const int32_t rightPulses = pulseDelta(rightCount, previousRight);
        previousLeft = leftCount;
        previousRight = rightCount;

        // Only the main loop changes modes. Consume the ISR flag atomically.
        __disable_irq();
        const bool pressed = buttonPending;
        buttonPending = false;
        __enable_irq();
        sinceButton += dt;
        const bool nextMode = pressed && sinceButton >= ControlConfig::buttonDebounce;
        if (nextMode) sinceButton = 0;
        bool turn = false;
        if (ble.readable()) {
            const char ch = ble.getc();
            turn = ch == 'T' || ch == 't';
        }
        float raw[6];
        for (int i = 0; i < 6; ++i) raw[i] = sensors[i]->read();
        const LineReading line = readLine(raw);
        const MotorCommand command = controller.update(
            dt, pot.read(), line, leftPulses, rightPulses, nextMode, turn);
        // Disable before applying any stop; write both commands before enabling.
        if (!command.enabled) enable = 0;
        motor1.setSignedSpeed(command.left);
        motor2.setSignedSpeed(command.right);
        enable = command.enabled ? 1 : 0;

        if (displayedState != controller.state()) {
            displayedState = controller.state();
            lcd.cls();
            lcd.locate(0, 0);
            lcd.printf("STATE%d", static_cast<int>(displayedState) + 1);
            if (controller.rotationFault()) lcd.printf(" turn timeout");
        }
        sinceTelemetry += dt;
        if (sinceTelemetry >= ControlConfig::telemetryPeriod) {
            sinceTelemetry = 0;
            if (controller.state() == STATE1) {
                pc.printf("T1:%d C1:%.2f\n", static_cast<int>(controller.targetRpm()),
                          controller.measuredRpm());
            } else if (controller.state() == STATE2 || controller.state() == STATE3) {
                char frame[128];
                formatTelemetry(frame, sizeof(frame), line);
                pc.printf("%s", frame);
            }
        }
        const uint32_t used = static_cast<uint32_t>(clock.read_us()) - start;
        const uint32_t periodUs = static_cast<uint32_t>(ControlConfig::period * 1000000);
        if (used < periodUs) wait_us(periodUs - used);
    }
}
