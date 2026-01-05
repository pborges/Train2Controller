#include "HardwareInputs.h"
#include "TrainData.h"
#include "Display.h"

bool HardwareInputs::lastEStopState = false;

bool HardwareInputs::begin() {
    Serial.println("Initializing hardware inputs...");

    // Configure E-STOP pin with internal pull-down
    // HIGH = Normal operation (switch connected to 3.3V)
    // LOW = Emergency stop (switch open or wire disconnected - fail-safe)
    pinMode(ESTOP_PIN, INPUT_PULLDOWN);

    // Read initial state and invert logic
    // Pin LOW (pulled down) = E-STOP ACTIVE
    // Pin HIGH (switch to 3.3V) = Normal operation
    bool pinState = digitalRead(ESTOP_PIN);
    g_eStopActive = !pinState;  // Invert: LOW pin = active E-STOP
    lastEStopState = g_eStopActive;

    Serial.printf("E-STOP pin initialized (GPIO %d): Pin=%s, Status=%s\n",
                  ESTOP_PIN, pinState ? "HIGH" : "LOW",
                  g_eStopActive ? "EMERGENCY STOP" : "Normal");

    return true;
}

void HardwareInputs::update() {
    // Read E-STOP pin and invert for active-low logic
    bool pinState = digitalRead(ESTOP_PIN);
    bool currentEStopActive = !pinState;  // LOW pin = E-STOP active

    // Check if state changed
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
}

bool HardwareInputs::isEStopActive() {
    return g_eStopActive;
}
