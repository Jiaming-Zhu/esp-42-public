#include "Motor.hpp"
#include "C12832.h"
#include "QEI.h"

// Motor 1 pins
DigitalOut mode1(A2);
DigitalOut direction1(A4);
PwmOut pwm1(A3);

// Motor 2 pins
DigitalOut mode2(D6);    //d6-mode
DigitalOut direction2(D4);    //d4-direction
PwmOut pwm2(D5);   //d5-pwm

InterruptIn CHA1(PH_0);
InterruptIn CHB1(PH_1);

InterruptIn CHA2(PC_14);
InterruptIn CHB2(PC_15);

// Enable pin shared by both motors
DigitalOut enable(D12);
C12832 lcd(D11,D13,D12,D7,D10);
QEI encoder1(PH_0,PH_1,NC,512,QEI::X2_ENCODING);
QEI encoder2(PC_14,PC_15,NC,512,QEI::X2_ENCODING);
int main() {
    // Create motor instances with shared enable pin
    Motor motor1(mode1, direction1, pwm1);
    Motor motor2(mode2, direction2, pwm2);
    

    // Set both motors to Unipolar mode
    motor1.setMode(Unipolar);
    motor2.setMode(Unipolar);
    
    // Set forward direction for both motors
    motor1.setDirection(true);  // Note: true = forward (may need to be reversed based on wiring)
    motor2.setDirection(true);
    
    // Enable motor drive board
    enable = 1;
    lcd.locate(0,0);
    lcd.printf("Motor running forward for 5s");
    motor1.setSpeed(75);   //for motor1 0 is full speed
    motor2.setSpeed(75);   //for motor2 0 is full speed
    wait(5);
    motor1.setDirection(false);
    motor2.setDirection(false);
    lcd.cls();
    lcd.printf("Motor running backward for 5s");
    wait(5);
    motor1.setSpeed(100);
    motor2.setSpeed(100);

    AnalogIn pot1(A0);
    AnalogIn pot2(A1);
    
    // Clear LCD and set text properties
    lcd.cls();
    lcd.locate(0, 0);

    float voltage1=0;
    float voltage2=0;
    float pulse1=0;
    float pulse2=0;

        // Display values on LCD
    while(1){
        voltage1 = pot1.read();
        voltage2 = pot2.read();
        pulse1 = encoder1.getPulses();
        pulse2 = encoder2.getPulses();
        lcd.locate(0, 0);
        lcd.printf("Pot1: %.1f", voltage1*100);
        lcd.printf("\tSpeed1: %.1f rpm",(float)(pulse1/(512*0.3)*60));
        lcd.locate(0, 15);
        lcd.printf("Pot2: %.1f", voltage2*100);
        lcd.printf("\tSpeed2: %.1f rpm",(float)(pulse2/(512*0.3)*60));

        motor1.setSpeed(voltage1*100);
        motor2.setSpeed(voltage2*100);
        

        wait(0.3);    
        
    }
    
    

    //enable=0;
}


