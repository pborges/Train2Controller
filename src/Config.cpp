#include "Config.h"
#include <SD.h>
#include <SPI.h>

// Pin definitions (from main.cpp)
#define TFT_SCK 12
#define TFT_MISO 13
#define TFT_MOSI 11
#define SD_CS 14

bool Config::begin() {
    // Initialize SD CS pin
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);
    delay(10);

    // Initialize SPI
    SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI);

    // Try to initialize SD card at different frequencies
    uint32_t frequencies[] = {4000000, 8000000, 10000000, 16000000};
    for (int i = 0; i < 4; i++) {
        if (SD.begin(SD_CS, SPI, frequencies[i])) {
            Serial.printf("SD card initialized at %d Hz\n", frequencies[i]);
            return true;
        }
        SD.end();
    }

    Serial.println("ERROR: SD card initialization failed");
    return false;
}

bool Config::loadConfig() {
    Serial.println("Loading configuration from SD card...");

    // Check if config file exists
    if (!SD.exists("/config.yml")) {
        Serial.println("config.yml not found");
        return false;
    }

    // Read config file
    String content = readFile("/config.yml");
    if (content.length() == 0) {
        Serial.println("ERROR: Failed to read config.yml");
        return false;
    }

    // Parse YAML content
    return parseYAML(content);
}

bool Config::saveConfig() {
    Serial.println("Saving configuration to SD card...");

    String yaml = "trains:\n";

    // Always save all 3 slots to maintain positions
    for (int i = 0; i < MAX_TRAINS; i++) {
        yaml += "  # Train Slot " + String(i + 1) + "\n";

        if (g_trainConfigs[i].assigned) {
            // Assigned slot - save full config
            yaml += "  - address: \"" + g_trainConfigs[i].address + "\"\n";
            yaml += "    name: \"" + g_trainConfigs[i].name + "\"\n";
            yaml += "    button1:\n";
            yaml += "      label: \"" + g_trainConfigs[i].button1.label + "\"\n";
            yaml += "      command: \"" + String(g_trainConfigs[i].button1.command) + "\"\n";
            yaml += "    button2:\n";
            yaml += "      label: \"" + g_trainConfigs[i].button2.label + "\"\n";
            yaml += "      command: \"" + String(g_trainConfigs[i].button2.command) + "\"\n";
        } else {
            // Unassigned slot - save empty address to maintain position
            yaml += "  - address: \"\"\n";
        }
        yaml += "\n";
    }

    return writeFile("/config.yml", yaml);
}

bool Config::parseYAML(const String& content) {
    Serial.println("Parsing YAML configuration...");

    int trainIndex = -1;
    String currentSection = "";

    // Split content into lines
    int lineStart = 0;
    for (int i = 0; i <= content.length(); i++) {
        if (i == content.length() || content[i] == '\n') {
            String line = content.substring(lineStart, i);
            lineStart = i + 1;

            line = trim(line);

            // Skip empty lines and comments
            if (line.length() == 0 || line[0] == '#') {
                continue;
            }

            // Check for train entry start (line starts with "- ")
            if (line.startsWith("- ")) {
                trainIndex++;
                if (trainIndex >= MAX_TRAINS) break;
                currentSection = "train";

                // Parse the "- address:" line if it's on same line
                String key, value;
                String addressLine = line.substring(2); // Remove "- "
                if (parseLine(addressLine, key, value)) {
                    if (key == "address") {
                        g_trainConfigs[trainIndex].address = value;
                        // Only mark as assigned if address is not empty
                        g_trainConfigs[trainIndex].assigned = (value.length() > 0);
                        Serial.printf("Slot %d: address='%s', assigned=%d\n",
                                    trainIndex, value.c_str(), g_trainConfigs[trainIndex].assigned);
                    }
                }
                continue;
            }

            // Parse key-value pairs
            String key, value;
            if (parseLine(line, key, value)) {
                if (trainIndex >= 0 && trainIndex < MAX_TRAINS) {
                    if (key == "address") {
                        g_trainConfigs[trainIndex].address = value;
                        // Only mark as assigned if address is not empty
                        g_trainConfigs[trainIndex].assigned = (value.length() > 0);
                    } else if (key == "name") {
                        g_trainConfigs[trainIndex].name = value;
                    } else if (key == "button1") {
                        currentSection = "button1";
                    } else if (key == "button2") {
                        currentSection = "button2";
                    } else if (key == "label") {
                        if (currentSection == "button1") {
                            g_trainConfigs[trainIndex].button1.label = value;
                        } else if (currentSection == "button2") {
                            g_trainConfigs[trainIndex].button2.label = value;
                        }
                    } else if (key == "command") {
                        if (value.length() > 0) {
                            if (currentSection == "button1") {
                                g_trainConfigs[trainIndex].button1.command = value[0];
                            } else if (currentSection == "button2") {
                                g_trainConfigs[trainIndex].button2.command = value[0];
                            }
                        }
                    }
                }
            }
        }
    }

    Serial.printf("Loaded %d train configurations\n", trainIndex + 1);
    return true;
}

String Config::readFile(const char* path) {
    File file = SD.open(path, FILE_READ);
    if (!file) {
        return "";
    }

    String content = file.readString();
    file.close();
    return content;
}

bool Config::writeFile(const char* path, const String& content) {
    File file = SD.open(path, FILE_WRITE);
    if (!file) {
        Serial.println("ERROR: Failed to open file for writing");
        return false;
    }

    size_t written = file.print(content);
    file.close();

    Serial.printf("Wrote %d bytes to %s\n", written, path);
    return written > 0;
}

String Config::trim(const String& str) {
    int start = 0;
    int end = str.length() - 1;

    while (start < str.length() && isspace(str[start])) start++;
    while (end >= start && isspace(str[end])) end--;

    return str.substring(start, end + 1);
}

bool Config::parseLine(const String& line, String& key, String& value) {
    int colonPos = line.indexOf(':');
    if (colonPos == -1) {
        return false;
    }

    key = trim(line.substring(0, colonPos));
    value = trim(line.substring(colonPos + 1));

    // Remove quotes from value
    if (value.length() >= 2 && value[0] == '"' && value[value.length() - 1] == '"') {
        value = value.substring(1, value.length() - 1);
    }

    return true;
}
