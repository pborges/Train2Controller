#ifndef HARDWAREINPUTS_H
#define HARDWAREINPUTS_H

#include <Arduino.h>

// E-STOP pin
#define ESTOP_PIN 47

// Speed potentiometer pins (ADC)
// NOTE: Must use ADC1 pins only! ADC2 doesn't work when BLE/WiFi is active
#define TRAIN1_SPEED_PIN 1   // ADC1_CH0
#define TRAIN2_SPEED_PIN 2   // ADC1_CH1
#define TRAIN3_SPEED_PIN 3   // ADC1_CH2 (changed from GPIO 20/ADC2_CH9)

// Direction toggle pins (digital inputs with pull-ups)
#define TRAIN1_DIR_PIN 42
#define TRAIN2_DIR_PIN 41
#define TRAIN3_DIR_PIN 40

// Effect button pins (digital inputs with pull-ups)
#define TRAIN1_BTN1_PIN 39
#define TRAIN1_BTN2_PIN 38
#define TRAIN2_BTN1_PIN 45  // Changed from 37 (boot loop)
#define TRAIN2_BTN2_PIN 19  // Changed from 36 (boot loop)
#define TRAIN3_BTN1_PIN 0   // Changed from 35 (boot loop) - Note: Boot mode pin, test carefully
#define TRAIN3_BTN2_PIN 21

// Speed mapping constants
// Note: SPEED_MIN and SPEED_MAX are defined in TrainData.h
#define ADC_MAX 4095

class HardwareInputs {
public:
    static bool begin();
    static void update();
    static bool isEStopActive();

private:
    static bool lastEStopState;
    static bool lastButtonStates[3][2];  // [train][button]

    static void updateEStop();
    static void updateSpeedControls();
    static void updateDirectionControls();
    static void updateEffectButtons();
    static uint8_t mapSpeedFromADC(uint16_t adcValue);
};

#endif // HARDWAREINPUTS_H
