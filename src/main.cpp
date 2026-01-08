#include <Arduino.h>
#include "TrainData.h"
#include "Config.h"
#include "Display.h"
#include "TouchHandler.h"
#include "HardwareInputs.h"
#include "BLEManager.h"

// Global train data arrays (defined in TrainData.h)
TrainConfig g_trainConfigs[MAX_TRAINS];
TrainState g_trainStates[MAX_TRAINS];
bool g_eStopActive = false;

// Demo data removed - now using hardware inputs

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n=== Train2 Controller v" VERSION " ===");
    Serial.println("Phase 3: BLE Communication");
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
    Serial.println("About to initialize hardware inputs...");
    if (!HardwareInputs::begin()) {
        Serial.println("WARNING: Hardware inputs failed to initialize");
    }
    Serial.println("Hardware inputs initialization complete!");

    // Initialize SD card and configuration
    Serial.println("About to initialize SD card...");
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

    // Initialize demo data for unassigned trains only
    // Assigned trains will get their values from hardware inputs
    Serial.println("Initializing train state data...");
    for (int i = 0; i < MAX_TRAINS; i++) {
        if (!g_trainConfigs[i].assigned) {
            g_trainStates[i].speed = 0;
            g_trainStates[i].direction = 'F';
            g_trainStates[i].button1Active = false;
            g_trainStates[i].button2Active = false;
            g_trainStates[i].connected = false;
        }
    }
    Serial.println("Train state data initialized!");

    // Initialize BLE
    Serial.println("About to initialize BLE...");
    if (!BLEManager::begin()) {
        Serial.println("WARNING: BLE initialization failed");
    } else {
        Serial.println("BLE initialized successfully");

        // Start BLE task on Core 1
        // This will handle auto-reconnect in the background
        BLEManager::startBLETask();
        Serial.println("BLE task will attempt to reconnect to configured trains in background");
    }

    // Show main UI
    Serial.println("About to show main UI...");
    Display::showMainUI();
    Serial.println("Main UI displayed!");

    Serial.println("\n=== Setup Complete ===");
    Serial.println("Hardware controls active:");
    Serial.println("  - Speed potentiometers (GPIO 1, 2, 3)");
    Serial.println("  - Direction toggles (GPIO 42, 41, 40)");
    Serial.println("  - Effect buttons (GPIO 39, 38, 45, 19, 0, 21)");
    Serial.println("  - E-STOP (GPIO 47)");
    Serial.println("Touch screen for train assignment and configuration.");
    Serial.println("BLE task running on Core 1 for continuous transmission.");
}

void loop() {
    // Update all hardware inputs (potentiometers, toggles, buttons, E-STOP)
    HardwareInputs::update();

    // Update touch handler
    TouchHandler::update();

    // Minimal delay for responsive input
    delay(1);
}
