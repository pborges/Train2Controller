#include <Arduino.h>
#include "TrainData.h"
#include "Config.h"
#include "Display.h"
#include "TouchHandler.h"
#include "HardwareInputs.h"

// Global train data arrays (defined in TrainData.h)
TrainConfig g_trainConfigs[MAX_TRAINS];
TrainState g_trainStates[MAX_TRAINS];
bool g_eStopActive = false;

// Initialize train states
void initTrainStates() {
    for (int i = 0; i < MAX_TRAINS; i++) {
        g_trainStates[i].speed = 0;
        g_trainStates[i].direction = 'F';
        g_trainStates[i].button1Active = false;
        g_trainStates[i].button2Active = false;
        g_trainStates[i].connected = false;
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n=== Train2 Controller v" VERSION " ===");
    Serial.println("Phase 1: UI Framework & Hardware Inputs");
    Serial.println("Initializing...\n");

    // Initialize display
    if (!Display::begin()) {
        Serial.println("FATAL: Display initialization failed!");
        while (1) delay(1000);
    }

    // Show boot screen
    Display::showBootScreen();
    delay(1000);

    // Initialize touch controller
    if (!TouchHandler::begin()) {
        Serial.println("WARNING: Touch controller failed to initialize");
    }

    // Initialize hardware inputs (E-STOP)
    if (!HardwareInputs::begin()) {
        Serial.println("WARNING: Hardware inputs failed to initialize");
    }

    // Initialize SD card and configuration
    if (Config::begin()) {
        Serial.println("SD card initialized successfully");

        // Load configuration
        if (Config::loadConfig()) {
            Serial.println("Configuration loaded from SD card");
        } else {
            Serial.println("Using default configuration");
        }
    } else {
        Serial.println("WARNING: SD card not available, using defaults");

        // Set up default config manually
        g_trainConfigs[0].assigned = false;
        g_trainConfigs[1].assigned = false;
        g_trainConfigs[2].assigned = false;
    }

    // Initialize train states
    initTrainStates();

    // Show main UI
    Display::showMainUI();

    Serial.println("\n=== Setup Complete ===");
    Serial.println("System ready. Touch screen to interact.");
}

void loop() {
    static unsigned long lastDisplayUpdate = 0;
    const unsigned long DISPLAY_UPDATE_INTERVAL = 100;  // Update display every 100ms

    // Update hardware inputs (E-STOP, pots, toggles, buttons)
    HardwareInputs::update();

    // Update touch handler
    TouchHandler::update();

    // Periodically update display to show current values
    if (millis() - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL) {
        Display::updateAllTrainSlots();
        lastDisplayUpdate = millis();
    }

    // Minimal delay for responsive touch
    delay(1);
}
