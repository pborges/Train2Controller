#ifndef TRAINDATA_H
#define TRAINDATA_H

#include <Arduino.h>

// Configuration parameters
#define SPEED_MIN 0
#define SPEED_MAX 99
#define VERSION "2.0"
#define MAX_TRAINS 3
#define MAX_SOUNDS 9
#define MAX_FUNCTIONS 9

// Train configuration (from config file)
struct TrainConfig {
    String address;                    // BLE MAC address (e.g., "AA:BB:CC:DD:EE:FF")
    String name;                       // Display name (e.g., "Express Locomotive")
    String sounds[MAX_SOUNDS];         // Available sound effect names (index 0 = S1, index 1 = S2, etc.)
    String functions[MAX_FUNCTIONS];   // Available function names (index 0 = F1, index 1 = F2, etc.)
    int soundCount;                    // Number of sounds defined
    int functionCount;                 // Number of functions defined
    String button1Command;             // Button 1 command code (e.g., "S1", "F2")
    String button2Command;             // Button 2 command code (e.g., "S2", "F1")
    bool assigned;                     // Whether this slot is assigned

    TrainConfig() : address(""), name("Not Assigned"), soundCount(0), functionCount(0),
                    button1Command("S1"), button2Command("S2"), assigned(false) {
        // Initialize default sounds
        sounds[0] = "Horn";
        sounds[1] = "Whistle";
        soundCount = 2;
    }

    // Derive button label from command code
    String getButtonLabel(const String& command) const {
        if (command.length() != 2) return "???";

        char type = command[0];
        int index = command[1] - '1';  // Convert ASCII '1'-'9' to 0-8

        if (index < 0 || index > 8) return "???";

        if (type == 'S' && index < soundCount) {
            return sounds[index];
        } else if (type == 'F' && index < functionCount) {
            return functions[index];
        }

        return "???";
    }
};

// Train runtime state
struct TrainState {
    uint8_t speed;            // Current speed (0-99)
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
