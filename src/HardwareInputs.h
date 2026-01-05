#ifndef HARDWAREINPUTS_H
#define HARDWAREINPUTS_H

#include <Arduino.h>

// E-STOP pin
#define ESTOP_PIN 47

class HardwareInputs {
public:
    static bool begin();
    static void update();
    static bool isEStopActive();

private:
    static bool lastEStopState;
};

#endif // HARDWAREINPUTS_H
