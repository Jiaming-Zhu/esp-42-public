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



// Enable pin shared by both motors
DigitalOut enable(D12);
C12832 lcd(D11,D13,D12,D7,D10);
QEI encoder1(PB_13,PB_14,NC,1024,QEI::X4_ENCODING);
QEI encoder2(PA_15,PB_3,NC,1024,QEI::X4_ENCODING);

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
    motor1.setSpeed(0);
    motor2.setSpeed(0);
    enable = 1;


    AnalogIn pot1(A0);
    AnalogIn pot2(A1);
    

    // Clear LCD and set text properties
    lcd.cls();
    lcd.locate(0, 0);

    float voltage1=0;
    float voltage2=0;
    int pulse1=0;
    int pulse2=0;


        // Display values on LCD
    while(1){
        voltage1 = pot1.read();  //motor2
        voltage2 = pot2.read(); //motor1
        pulse1=-encoder1.getPulses();
        pulse2=encoder2.getPulses();
        lcd.locate(0, 0);
        lcd.printf("PWM1: %03.0f", 100 - voltage2 * 100);  
        lcd.printf(" Speed1: %03.0f rpm", (float)pulse1 * 0.1953125);  
        lcd.locate(0, 15);
        lcd.printf("PWM2: %03.0f", 100 - voltage1 * 100);  
        lcd.printf(" Speed2: %03.0f rpm", (float)pulse2 * 0.1953125);  


        motor1.setSpeed(100-voltage1*100);
        motor2.setSpeed(100-voltage2*100);
        encoder1.reset();
        encoder2.reset();
        wait(0.3);    
    }
    
    

    //enable=0;
}


