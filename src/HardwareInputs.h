#ifndef HARDWAREINPUTS_H
#define HARDWAREINPUTS_H

#include <Arduino.h>

// E-STOP pin
#define ESTOP_PIN 47

// Speed control (ADC) pins
#define SPEED1_PIN 1   // ADC1_CH0
#define SPEED2_PIN 2   // ADC1_CH1
#define SPEED3_PIN 20  // ADC2_CH9

// Direction toggle pins
#define DIR1_PIN 42
#define DIR2_PIN 41
#define DIR3_PIN 40

// Effect button pins
#define BUTTON1_1_PIN 39  // Train 1 Button 1
#define BUTTON1_2_PIN 38  // Train 1 Button 2
#define BUTTON2_1_PIN 37  // Train 2 Button 1
#define BUTTON2_2_PIN 36  // Train 2 Button 2
#define BUTTON3_1_PIN 35  // Train 3 Button 1
#define BUTTON3_2_PIN 21  // Train 3 Button 2

// ADC configuration
#define ADC_MAX 4095
#define SPEED_DEADZONE 50  // ADC units of deadzone at bottom

class HardwareInputs {
public:
    static bool begin();
    static void update();
    static bool isEStopActive();

private:
    static bool lastEStopState;
    static bool lastButton1_1State;
    static bool lastButton1_2State;
    static bool lastButton2_1State;
    static bool lastButton2_2State;
    static bool lastButton3_1State;
    static bool lastButton3_2State;

    static uint8_t readSpeed(uint8_t pin);
    static void updateButtons();
};

#endif // HARDWAREINPUTS_H
