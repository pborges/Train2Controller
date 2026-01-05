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

// Demo data for Phase 1 testing
void setupDemoData() {
    // Train 1: Express Loco (demo values)
    g_trainStates[0].speed = 200;
    g_trainStates[0].direction = 'F';
    g_trainStates[0].button1Active = false;
    g_trainStates[0].button2Active = false;
    g_trainStates[0].connected = false;

    // Train 2: Not assigned
    g_trainStates[1].speed = 0;
    g_trainStates[1].direction = 'F';
    g_trainStates[1].button1Active = false;
    g_trainStates[1].button2Active = false;
    g_trainStates[1].connected = false;

    // Train 3: Freight Train (demo values)
    g_trainStates[2].speed = 150;
    g_trainStates[2].direction = 'R';
    g_trainStates[2].button1Active = false;
    g_trainStates[2].button2Active = false;
    g_trainStates[2].connected = false;
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n=== Train2 Controller v" VERSION " ===");
    Serial.println("Phase 1: UI Framework & Configuration");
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

    // Setup demo data for Phase 1
    setupDemoData();

    // Show main UI
    Display::showMainUI();

    Serial.println("\n=== Setup Complete ===");
    Serial.println("System ready. Touch screen to interact.");
}

void loop() {
    // Update hardware inputs (E-STOP)
    HardwareInputs::update();

    // Update touch handler
    TouchHandler::update();

    // Minimal delay for responsive touch
    delay(1);
}
