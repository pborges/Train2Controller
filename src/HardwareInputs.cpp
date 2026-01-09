#include "HardwareInputs.h"
#include "TrainData.h"
#include "Display.h"

bool HardwareInputs::lastEStopState = false;
bool HardwareInputs::lastButtonStates[3][2] = {{false, false}, {false, false}, {false, false}};

bool HardwareInputs::begin() {
    Serial.println("Initializing hardware inputs...");

    // Configure E-STOP pin with internal pull-down
    // HIGH = Normal operation (switch connected to 3.3V)
    // LOW = Emergency stop (switch open or wire disconnected - fail-safe)
    Serial.printf("Configuring E-STOP pin (GPIO %d)...\n", ESTOP_PIN);
    pinMode(ESTOP_PIN, INPUT_PULLDOWN);
    Serial.println("E-STOP pin configured OK");

    // Configure direction toggle pins with internal pull-ups
    // LOW = Reverse, HIGH = Forward
    // NOTE: These are JTAG pins (40=MTDO, 41=MTDI, 42=MTMS)
    Serial.printf("Configuring Train 1 direction pin (GPIO %d)...\n", TRAIN1_DIR_PIN);
    pinMode(TRAIN1_DIR_PIN, INPUT_PULLUP);
    Serial.println("Train 1 direction OK");

    Serial.printf("Configuring Train 2 direction pin (GPIO %d)...\n", TRAIN2_DIR_PIN);
    pinMode(TRAIN2_DIR_PIN, INPUT_PULLUP);
    Serial.println("Train 2 direction OK");

    Serial.printf("Configuring Train 3 direction pin (GPIO %d)...\n", TRAIN3_DIR_PIN);
    pinMode(TRAIN3_DIR_PIN, INPUT_PULLUP);
    Serial.println("Train 3 direction OK");

    // Configure effect button pins with internal pull-ups
    // Active LOW (button pressed = LOW)
    Serial.printf("Configuring Train 1 Button 1 (GPIO %d)...\n", TRAIN1_BTN1_PIN);
    pinMode(TRAIN1_BTN1_PIN, INPUT_PULLUP);
    Serial.println("Train 1 Button 1 OK");

    Serial.printf("Configuring Train 1 Button 2 (GPIO %d)...\n", TRAIN1_BTN2_PIN);
    pinMode(TRAIN1_BTN2_PIN, INPUT_PULLUP);
    Serial.println("Train 1 Button 2 OK");

    Serial.printf("Configuring Train 2 Button 1 (GPIO %d)...\n", TRAIN2_BTN1_PIN);
    pinMode(TRAIN2_BTN1_PIN, INPUT_PULLUP);
    Serial.println("Train 2 Button 1 OK");

    Serial.printf("Configuring Train 2 Button 2 (GPIO %d)...\n", TRAIN2_BTN2_PIN);
    pinMode(TRAIN2_BTN2_PIN, INPUT_PULLUP);
    Serial.println("Train 2 Button 2 OK");

    Serial.printf("Configuring Train 3 Button 1 (GPIO %d)...\n", TRAIN3_BTN1_PIN);
    pinMode(TRAIN3_BTN1_PIN, INPUT_PULLUP);
    Serial.println("Train 3 Button 1 OK");

    Serial.printf("Configuring Train 3 Button 2 (GPIO %d)...\n", TRAIN3_BTN2_PIN);
    pinMode(TRAIN3_BTN2_PIN, INPUT_PULLUP);
    Serial.println("Train 3 Button 2 OK");

    // Configure ADC for speed potentiometers
    Serial.println("Configuring ADC resolution...");
    analogReadResolution(12);  // 12-bit ADC (0-4095)
    Serial.println("ADC resolution OK");

    // Set per-pin attenuation for full 0-3.3V range
    Serial.println("Configuring ADC attenuation per pin...");
    analogSetPinAttenuation(TRAIN1_SPEED_PIN, ADC_11db);
    analogSetPinAttenuation(TRAIN2_SPEED_PIN, ADC_11db);
    analogSetPinAttenuation(TRAIN3_SPEED_PIN, ADC_11db);
    Serial.println("ADC attenuation OK");

    // Read initial E-STOP state
    bool pinState = digitalRead(ESTOP_PIN);
    g_eStopActive = !pinState;  // Invert: LOW pin = active E-STOP
    lastEStopState = g_eStopActive;

    Serial.printf("E-STOP pin initialized (GPIO %d): Pin=%s, Status=%s\n",
                  ESTOP_PIN, pinState ? "HIGH" : "LOW",
                  g_eStopActive ? "EMERGENCY STOP" : "Normal");

    Serial.println("Speed potentiometers initialized (ADC 12-bit, 0-3.3V)");
    Serial.println("Direction toggles initialized (pull-up, LOW=Forward, HIGH=Reverse)");
    Serial.println("Effect buttons initialized (pull-up, active LOW)");

    return true;
}

void HardwareInputs::update() {
    static bool firstRun = true;
    if (firstRun) {
        Serial.println("HardwareInputs::update() - FIRST RUN");
        firstRun = false;
    }

    updateEStop();
    updateSpeedControls();
    updateDirectionControls();
    updateEffectButtons();
}

void HardwareInputs::updateEStop() {
    static bool firstRun = true;
    if (firstRun) {
        Serial.println("  updateEStop() starting...");
        firstRun = false;
    }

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
            // BLE task will automatically transmit the updated state
            for (int i = 0; i < MAX_TRAINS; i++) {
                if (g_trainConfigs[i].assigned) {
                    g_trainStates[i].speed = 0;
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

void HardwareInputs::updateSpeedControls() {
    static bool firstRun = true;
    if (firstRun) {
        Serial.println("  updateSpeedControls() starting...");
        firstRun = false;
    }

    // Read speed potentiometers and update train states
    const uint8_t speedPins[MAX_TRAINS] = {TRAIN1_SPEED_PIN, TRAIN2_SPEED_PIN, TRAIN3_SPEED_PIN};

    for (int i = 0; i < MAX_TRAINS; i++) {
        if (!g_trainConfigs[i].assigned) continue;

        // Read ADC value (0-4095)
        uint16_t adcValue = analogRead(speedPins[i]);

        // Map to speed range (0-99) or 0 if E-STOP active
        uint8_t newSpeed;
        if (g_eStopActive) {
            newSpeed = 0;
        } else {
            newSpeed = mapSpeedFromADC(adcValue);
        }

        // Update state if changed
        if (g_trainStates[i].speed != newSpeed) {
            g_trainStates[i].speed = newSpeed;
            // Redraw only the speed (fast, no flicker)
            Display::updateTrainSpeed(i);
            // BLE task automatically transmits updated state
        }
    }
}

void HardwareInputs::updateDirectionControls() {
    static bool firstRun = true;
    if (firstRun) {
        Serial.println("  updateDirectionControls() starting...");
        firstRun = false;
    }

    // Read direction toggles and update train states
    const uint8_t dirPins[MAX_TRAINS] = {TRAIN1_DIR_PIN, TRAIN2_DIR_PIN, TRAIN3_DIR_PIN};

    for (int i = 0; i < MAX_TRAINS; i++) {
        if (!g_trainConfigs[i].assigned) continue;

        // Read direction pin (LOW=Reverse, HIGH=Forward)
        bool pinState = digitalRead(dirPins[i]);
        char newDirection = pinState ? 'F' : 'R';

        // Update state if changed
        if (g_trainStates[i].direction != newDirection) {
            g_trainStates[i].direction = newDirection;
            Serial.printf("Train %d direction changed: %s\n", i + 1, newDirection == 'F' ? "Forward" : "Reverse");
            // Redraw this train's display
            Display::updateTrainSlot(i);
            // BLE task automatically transmits updated state
        }
    }
}

void HardwareInputs::updateEffectButtons() {
    static bool firstRun = true;
    if (firstRun) {
        Serial.println("  updateEffectButtons() starting...");
        firstRun = false;
    }

    // Button pin mappings
    const uint8_t button1Pins[MAX_TRAINS] = {TRAIN1_BTN1_PIN, TRAIN2_BTN1_PIN, TRAIN3_BTN1_PIN};
    const uint8_t button2Pins[MAX_TRAINS] = {TRAIN1_BTN2_PIN, TRAIN2_BTN2_PIN, TRAIN3_BTN2_PIN};

    for (int i = 0; i < MAX_TRAINS; i++) {
        if (!g_trainConfigs[i].assigned) continue;

        // Read button states (active LOW)
        bool btn1Pressed = !digitalRead(button1Pins[i]);
        bool btn2Pressed = !digitalRead(button2Pins[i]);

        // Update button 1 state if changed
        if (btn1Pressed != lastButtonStates[i][0]) {
            lastButtonStates[i][0] = btn1Pressed;
            g_trainStates[i].button1Active = btn1Pressed;
            Serial.printf("Train %d Button 1 (%s): %s\n",
                         i + 1, g_trainConfigs[i].getButtonLabel(g_trainConfigs[i].button1Command).c_str(),
                         btn1Pressed ? "PRESSED" : "Released");
            // Redraw only the buttons (fast, no flicker)
            Display::updateTrainButtons(i);
            // BLE task automatically transmits updated state
        }

        // Update button 2 state if changed
        if (btn2Pressed != lastButtonStates[i][1]) {
            lastButtonStates[i][1] = btn2Pressed;
            g_trainStates[i].button2Active = btn2Pressed;
            Serial.printf("Train %d Button 2 (%s): %s\n",
                         i + 1, g_trainConfigs[i].getButtonLabel(g_trainConfigs[i].button2Command).c_str(),
                         btn2Pressed ? "PRESSED" : "Released");
            // Redraw only the buttons (fast, no flicker)
            Display::updateTrainButtons(i);
            // BLE task automatically transmits updated state
        }
    }
}

uint8_t HardwareInputs::mapSpeedFromADC(uint16_t adcValue) {
    // Map ADC value (0-4095) to speed range (0-99)
    // INVERTED: slider up (low voltage, ADC 0) = 99 (full speed)
    //           slider down (high voltage, ADC ~4094) = 1 (slow)
    //           slider at bottom (ADC 4095) = 0 (stop/deadband)

    // Deadband at very bottom (high ADC values)
    if (adcValue >= 4095) {
        return 0;  // Stopped (slider all the way down)
    }

    // Map 0-4094 to 99-1 (inverted: low ADC = high speed)
    uint8_t speed = map(adcValue, 0, 4094, 99, 1);

    return speed;
}

bool HardwareInputs::isEStopActive() {
    return g_eStopActive;
}
