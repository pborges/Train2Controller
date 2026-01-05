#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include "TrainData.h"

class Config {
public:
    // Initialize SD card and configuration system
    static bool begin();

    // Load configuration from SD card
    static bool loadConfig();

    // Save configuration to SD card
    static bool saveConfig();

    // Create default config.yml file
    static bool createDefaultConfig();

private:
    static bool parseYAML(const String& content);
    static String readFile(const char* path);
    static bool writeFile(const char* path, const String& content);
    static String trim(const String& str);
    static bool parseLine(const String& line, String& key, String& value);
};

#endif // CONFIG_H
