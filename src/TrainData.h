#ifndef TRAINDATA_H
#define TRAINDATA_H

#include <Arduino.h>

// Configuration parameters
#define SPEED_MIN 175
#define SPEED_MAX 255
#define VERSION "2.0"
#define MAX_TRAINS 3

// Button configuration
struct ButtonConfig {
    String label;      // Display name (e.g., "Horn", "Whistle")
    char command;      // Command character (e.g., 'H', 'W')

    ButtonConfig() : label(""), command('_') {}
    ButtonConfig(const String& l, char c) : label(l), command(c) {}
};

// Train configuration (from config file)
struct TrainConfig {
    String address;           // BLE MAC address (e.g., "AA:BB:CC:DD:EE:FF")
    String name;              // Display name (e.g., "Express Locomotive")
    ButtonConfig button1;     // Button 1 config
    ButtonConfig button2;     // Button 2 config
    bool assigned;            // Whether this slot is assigned

    TrainConfig() : address(""), name("Not Assigned"), assigned(false) {
        button1 = ButtonConfig("Horn", 'H');
        button2 = ButtonConfig("Whistle", 'W');
    }
};

// Train runtime state
struct TrainState {
    uint8_t speed;            // Current speed (0-255)
    char direction;           // 'F' or 'R'
    bool button1Active;       // Button 1 pressed
    bool button2Active;       // Button 2 pressed
    bool connected;           // BLE connection status

    TrainState() : speed(0), direction('F'), button1Active(false),
                   button2Active(false), connected(false) {}
};

// Global train data arrays
extern TrainConfig g_trainConfigs[MAX_TRAINS];
extern TrainState g_trainStates[MAX_TRAINS];

// E-STOP state
extern bool g_eStopActive;

#endif // TRAINDATA_H
