#include "HardwareInputs.h"
#include "TrainData.h"
#include "Display.h"

bool HardwareInputs::lastEStopState = false;
bool HardwareInputs::lastButton1_1State = false;
bool HardwareInputs::lastButton1_2State = false;
bool HardwareInputs::lastButton2_1State = false;
bool HardwareInputs::lastButton2_2State = false;
bool HardwareInputs::lastButton3_1State = false;
bool HardwareInputs::lastButton3_2State = false;

bool HardwareInputs::begin() {
    Serial.println("Initializing hardware inputs...");

    // Configure E-STOP pin with internal pull-down
    // HIGH = Normal operation (switch connected to 3.3V)
    // LOW = Emergency stop (switch open or wire disconnected - fail-safe)
    pinMode(ESTOP_PIN, INPUT_PULLDOWN);

    // Configure speed ADC pins
    pinMode(SPEED1_PIN, INPUT);
    pinMode(SPEED2_PIN, INPUT);
    pinMode(SPEED3_PIN, INPUT);

    // Configure direction toggle pins with internal pull-ups
    // LOW = Forward, HIGH = Reverse
    pinMode(DIR1_PIN, INPUT_PULLUP);
    pinMode(DIR2_PIN, INPUT_PULLUP);
    pinMode(DIR3_PIN, INPUT_PULLUP);

    // Configure effect button pins with internal pull-ups
    // LOW = Pressed, HIGH = Released
    pinMode(BUTTON1_1_PIN, INPUT_PULLUP);
    pinMode(BUTTON1_2_PIN, INPUT_PULLUP);
    pinMode(BUTTON2_1_PIN, INPUT_PULLUP);
    pinMode(BUTTON2_2_PIN, INPUT_PULLUP);
    pinMode(BUTTON3_1_PIN, INPUT_PULLUP);
    pinMode(BUTTON3_2_PIN, INPUT_PULLUP);

    // Read initial E-STOP state
    bool pinState = digitalRead(ESTOP_PIN);
    g_eStopActive = !pinState;  // Invert: LOW pin = active E-STOP
    lastEStopState = g_eStopActive;

    Serial.printf("E-STOP pin initialized (GPIO %d): Pin=%s, Status=%s\n",
                  ESTOP_PIN, pinState ? "HIGH" : "LOW",
                  g_eStopActive ? "EMERGENCY STOP" : "Normal");

    // Read initial button states
    lastButton1_1State = !digitalRead(BUTTON1_1_PIN);
    lastButton1_2State = !digitalRead(BUTTON1_2_PIN);
    lastButton2_1State = !digitalRead(BUTTON2_1_PIN);
    lastButton2_2State = !digitalRead(BUTTON2_2_PIN);
    lastButton3_1State = !digitalRead(BUTTON3_1_PIN);
    lastButton3_2State = !digitalRead(BUTTON3_2_PIN);

    Serial.println("All hardware inputs initialized");
    return true;
}

void HardwareInputs::update() {
    // Read E-STOP pin and invert for active-low logic
    bool pinState = digitalRead(ESTOP_PIN);
    bool currentEStopActive = !pinState;  // LOW pin = E-STOP active

    // Check if E-STOP state changed
    if (currentEStopActive != lastEStopState) {
        lastEStopState = currentEStopActive;
        g_eStopActive = currentEStopActive;

        Serial.printf("E-STOP state changed: Pin=%s, Status=%s\n",
                      pinState ? "HIGH" : "LOW",
                      g_eStopActive ? "EMERGENCY STOP" : "Normal");

        if (g_eStopActive) {
            Serial.println("*** EMERGENCY STOP ACTIVATED! ***");

            // Stop all trains (set speed to 0)
            for (int i = 0; i < MAX_TRAINS; i++) {
                if (g_trainConfigs[i].assigned) {
                    g_trainStates[i].speed = 0;
                    // TODO: Send stop command via BLE when Phase 2 is implemented
                }
            }
        } else {
            Serial.println("E-STOP released - normal operation resumed");
        }

        // Update display border color
        Display::updateEStopBorder();

        // Redraw train slots to show updated speeds
        Display::updateAllTrainSlots();
    }

    // Only read controls if E-STOP is not active
    if (!g_eStopActive) {
        // Read speed potentiometers for assigned trains
        if (g_trainConfigs[0].assigned) {
            g_trainStates[0].speed = readSpeed(SPEED1_PIN);
            g_trainStates[0].direction = digitalRead(DIR1_PIN) ? 'R' : 'F';
        }
        if (g_trainConfigs[1].assigned) {
            g_trainStates[1].speed = readSpeed(SPEED2_PIN);
            g_trainStates[1].direction = digitalRead(DIR2_PIN) ? 'R' : 'F';
        }
        if (g_trainConfigs[2].assigned) {
            g_trainStates[2].speed = readSpeed(SPEED3_PIN);
            g_trainStates[2].direction = digitalRead(DIR3_PIN) ? 'R' : 'F';
        }

        // Update effect buttons
        updateButtons();
    }
}

bool HardwareInputs::isEStopActive() {
    return g_eStopActive;
}

uint8_t HardwareInputs::readSpeed(uint8_t pin) {
    // Read ADC value (0-4095)
    int adcValue = analogRead(pin);

    // Apply deadzone at bottom
    if (adcValue < SPEED_DEADZONE) {
        return 0;  // Stopped
    }

    // Map ADC range (DEADZONE to 4095) to speed range (SPEED_MIN to SPEED_MAX)
    // Using map() function: map(value, fromLow, fromHigh, toLow, toHigh)
    uint8_t speed = map(adcValue, SPEED_DEADZONE, ADC_MAX, SPEED_MIN, SPEED_MAX);

    // Constrain to valid range
    return constrain(speed, SPEED_MIN, SPEED_MAX);
}

void HardwareInputs::updateButtons() {
    // Read all button states (active LOW with pull-up)
    bool button1_1 = !digitalRead(BUTTON1_1_PIN);
    bool button1_2 = !digitalRead(BUTTON1_2_PIN);
    bool button2_1 = !digitalRead(BUTTON2_1_PIN);
    bool button2_2 = !digitalRead(BUTTON2_2_PIN);
    bool button3_1 = !digitalRead(BUTTON3_1_PIN);
    bool button3_2 = !digitalRead(BUTTON3_2_PIN);

    // Update train 1 buttons
    if (g_trainConfigs[0].assigned) {
        if (button1_1 != lastButton1_1State) {
            g_trainStates[0].button1Active = button1_1;
            lastButton1_1State = button1_1;
            Serial.printf("Train 1 Button 1: %s\n", button1_1 ? "PRESSED" : "RELEASED");
        }
        if (button1_2 != lastButton1_2State) {
            g_trainStates[0].button2Active = button1_2;
            lastButton1_2State = button1_2;
            Serial.printf("Train 1 Button 2: %s\n", button1_2 ? "PRESSED" : "RELEASED");
        }
    }

    // Update train 2 buttons
    if (g_trainConfigs[1].assigned) {
        if (button2_1 != lastButton2_1State) {
            g_trainStates[1].button1Active = button2_1;
            lastButton2_1State = button2_1;
            Serial.printf("Train 2 Button 1: %s\n", button2_1 ? "PRESSED" : "RELEASED");
        }
        if (button2_2 != lastButton2_2State) {
            g_trainStates[1].button2Active = button2_2;
            lastButton2_2State = button2_2;
            Serial.printf("Train 2 Button 2: %s\n", button2_2 ? "PRESSED" : "RELEASED");
        }
    }

    // Update train 3 buttons
    if (g_trainConfigs[2].assigned) {
        if (button3_1 != lastButton3_1State) {
            g_trainStates[2].button1Active = button3_1;
            lastButton3_1State = button3_1;
            Serial.printf("Train 3 Button 1: %s\n", button3_1 ? "PRESSED" : "RELEASED");
        }
        if (button3_2 != lastButton3_2State) {
            g_trainStates[2].button2Active = button3_2;
            lastButton3_2State = button3_2;
            Serial.printf("Train 3 Button 2: %s\n", button3_2 ? "PRESSED" : "RELEASED");
        }
    }
}
