#include "BLEManager.h"
#include "Display.h"
#include <Arduino.h>

// Debug logging (set to 1 to enable, 0 to disable)
#define DEBUG_BLE 0

#if DEBUG_BLE
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
  #define DEBUG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

// Static member initialization
TrainConnection BLEManager::connections[MAX_TRAINS];
SemaphoreHandle_t BLEManager::stateMutex = nullptr;
TaskHandle_t BLEManager::bleTaskHandle = nullptr;
BLEScan* BLEManager::scanner = nullptr;
bool BLEManager::scanActive = false;
ScanResult BLEManager::scanResults[MAX_SCAN_RESULTS];
int BLEManager::scanResultCount = 0;
bool BLEManager::initialReconnectDone = false;

bool BLEManager::begin() {
    DEBUG_PRINTLN("Initializing BLE...");

    // Initialize all connections as disconnected
    for (int i = 0; i < MAX_TRAINS; i++) {
        connections[i].client = nullptr;
        connections[i].rxCharacteristic = nullptr;
        connections[i].txCharacteristic = nullptr;
        connections[i].connected = false;
        connections[i].address = "";
        connections[i].lastTransmit = 0;
        connections[i].lastSuccessfulTransmit = 0;
        connections[i].failedTransmitCount = 0;
    }

    // Create mutex for thread-safe access to train state
    stateMutex = xSemaphoreCreateMutex();
    if (stateMutex == nullptr) {
        DEBUG_PRINTLN("Failed to create BLE mutex!");
        return false;
    }

    // Initialize BLE device
    BLEDevice::init("Train2Controller");
    DEBUG_PRINTLN("BLE device initialized");

    // Create scanner
    scanner = BLEDevice::getScan();
    scanner->setAdvertisedDeviceCallbacks(new TrainScanCallbacks());
    scanner->setActiveScan(true);
    scanner->setInterval(100);
    scanner->setWindow(99);

    DEBUG_PRINTLN("BLE initialized successfully");
    return true;
}

void BLEManager::startBLETask() {
    DEBUG_PRINTLN("Starting BLE task on Core 1...");

    xTaskCreatePinnedToCore(
        bleTask,           // Task function
        "BLE_Task",        // Name
        8192,              // Stack size
        nullptr,           // Parameters
        1,                 // Priority
        &bleTaskHandle,    // Task handle
        1                  // Core 1 (Core 0 is for main loop)
    );

    DEBUG_PRINTLN("BLE task started");
}

bool BLEManager::startScan() {
    if (scanActive) {
        DEBUG_PRINTLN("Scan already in progress");
        return false;
    }

    DEBUG_PRINTLN("Starting BLE scan...");
    scanResultCount = 0;
    scanActive = true;

    // Start scan asynchronously (will be completed in BLE task)
    BLEScanResults results = scanner->start(SCAN_TIME_SECONDS, false);

    // Process results
    int deviceCount = results.getCount();
    DEBUG_PRINTF("Found %d BLE devices:\n", deviceCount);

    // First, list ALL devices found
    for (int i = 0; i < deviceCount; i++) {
        BLEAdvertisedDevice device = results.getDevice(i);
        String deviceName = device.getName().c_str();
        if (deviceName.length() == 0) {
            deviceName = "(unnamed)";
        }
        DEBUG_PRINTF("  Device %d: %s (%s) RSSI: %d\n",
            i + 1, deviceName.c_str(),
            device.getAddress().toString().c_str(), device.getRSSI());
    }

    DEBUG_PRINTLN("\nFiltering for trains (name contains 'TRAIN-' or has NUS service):");

    // Now filter for trains
    for (int i = 0; i < deviceCount && scanResultCount < MAX_SCAN_RESULTS; i++) {
        BLEAdvertisedDevice device = results.getDevice(i);
        String deviceName = device.getName().c_str();

        // Filter: accept devices with "TRAIN-" in name or with NUS service
        bool isTrain = deviceName.indexOf("TRAIN-") >= 0;
        if (!isTrain && device.haveServiceUUID()) {
            isTrain = device.isAdvertisingService(BLEUUID(NUS_SERVICE_UUID));
        }

        if (isTrain) {
            scanResults[scanResultCount].name = deviceName;
            scanResults[scanResultCount].address = device.getAddress().toString().c_str();
            scanResults[scanResultCount].rssi = device.getRSSI();
            scanResultCount++;

            DEBUG_PRINTF("  MATCH [%d]: %s (%s) RSSI: %d\n",
                scanResultCount, deviceName.c_str(),
                device.getAddress().toString().c_str(), device.getRSSI());
        }
    }

    scanner->clearResults();
    scanActive = false;

    DEBUG_PRINTF("Scan complete: %d trains found\n", scanResultCount);
    return true;
}

bool BLEManager::isScanActive() {
    return scanActive;
}

int BLEManager::getScanResultCount() {
    return scanResultCount;
}

ScanResult BLEManager::getScanResult(int index) {
    if (index >= 0 && index < scanResultCount) {
        return scanResults[index];
    }
    return {"", "", 0};
}

void BLEManager::clearScanResults() {
    scanResultCount = 0;
}

bool BLEManager::connectToTrain(int slotIndex, const String& address) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) {
        DEBUG_PRINTLN("Invalid slot index");
        return false;
    }

    DEBUG_PRINTF("Connecting to train at %s for slot %d...\n", address.c_str(), slotIndex);

    // Disconnect existing connection if any
    if (connections[slotIndex].connected) {
        disconnectTrain(slotIndex);
    }

    // Create new BLE client
    connections[slotIndex].client = BLEDevice::createClient();
    connections[slotIndex].address = address;

    // Connect to the train (BLE stack has ~30 second internal timeout)
    DEBUG_PRINTF("Attempting connection to %s...\n", address.c_str());
    unsigned long startTime = millis();

    if (!connections[slotIndex].client->connect(BLEAddress(address.c_str()))) {
        unsigned long duration = millis() - startTime;
        DEBUG_PRINTF("Failed to connect to train (took %lu ms) - device may be offline\n", duration);
        delete connections[slotIndex].client;
        connections[slotIndex].client = nullptr;
        return false;
    }

    unsigned long duration = millis() - startTime;
    DEBUG_PRINTF("Connection established in %lu ms\n", duration);

    DEBUG_PRINTLN("Connected! Getting Nordic UART Service...");

    // Get Nordic UART Service
    BLERemoteService* service = connections[slotIndex].client->getService(NUS_SERVICE_UUID);
    if (service == nullptr) {
        DEBUG_PRINTLN("Failed to find NUS service - device may not be a Train2 locomotive");
        connections[slotIndex].client->disconnect();
        delete connections[slotIndex].client;
        connections[slotIndex].client = nullptr;
        return false;
    }

    DEBUG_PRINTLN("NUS service found, getting RX characteristic...");

    // Get RX characteristic (Controller → Train)
    connections[slotIndex].rxCharacteristic = service->getCharacteristic(NUS_CHARACTERISTIC_RX);
    if (connections[slotIndex].rxCharacteristic == nullptr) {
        DEBUG_PRINTLN("Failed to find RX characteristic");
        connections[slotIndex].client->disconnect();
        delete connections[slotIndex].client;
        connections[slotIndex].client = nullptr;
        return false;
    }

    // Get TX characteristic (Train → Controller) - optional for now
    connections[slotIndex].txCharacteristic = service->getCharacteristic(NUS_CHARACTERISTIC_TX);

    connections[slotIndex].connected = true;
    connections[slotIndex].lastTransmit = millis();
    connections[slotIndex].lastSuccessfulTransmit = millis();
    connections[slotIndex].failedTransmitCount = 0;

    // Update train state
    if (xSemaphoreTake(stateMutex, portMAX_DELAY)) {
        g_trainStates[slotIndex].connected = true;
        xSemaphoreGive(stateMutex);
    }

    DEBUG_PRINTF("Successfully connected to train in slot %d\n", slotIndex);
    return true;
}

void BLEManager::disconnectTrain(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;

    DEBUG_PRINTF("Disconnecting train in slot %d...\n", slotIndex);

    if (connections[slotIndex].client != nullptr) {
        if (connections[slotIndex].connected) {
            connections[slotIndex].client->disconnect();
        }
        delete connections[slotIndex].client;
        connections[slotIndex].client = nullptr;
    }

    connections[slotIndex].rxCharacteristic = nullptr;
    connections[slotIndex].txCharacteristic = nullptr;
    connections[slotIndex].connected = false;
    connections[slotIndex].address = "";
    connections[slotIndex].lastSuccessfulTransmit = 0;
    connections[slotIndex].failedTransmitCount = 0;

    // Update train state
    if (xSemaphoreTake(stateMutex, portMAX_DELAY)) {
        g_trainStates[slotIndex].connected = false;
        xSemaphoreGive(stateMutex);
    }

    DEBUG_PRINTF("Train in slot %d disconnected\n", slotIndex);
}

bool BLEManager::isTrainConnected(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return false;
    return connections[slotIndex].connected;
}

void BLEManager::buildCommandPacket(int slotIndex, char* buffer) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;

    TrainState& state = g_trainStates[slotIndex];
    TrainConfig& config = g_trainConfigs[slotIndex];

    // Build packet: [Direction][Speed:3][Sound]\n
    // Example: F255H\n (Forward, speed 255, horn)

    char direction = state.direction;
    uint8_t speed = state.speed;
    char sound = '_';  // Default: no sound

    // Determine sound effect based on active buttons
    if (state.button1Active) {
        sound = config.button1.command;
        DEBUG_PRINTF("[BLE] Slot %d: Button1 active, command='%c'\n", slotIndex, sound);
    } else if (state.button2Active) {
        sound = config.button2.command;
        DEBUG_PRINTF("[BLE] Slot %d: Button2 active, command='%c'\n", slotIndex, sound);
    }

    // Format: D###S\n (6 characters including newline)
    sprintf(buffer, "%c%03d%c\n", direction, speed, sound);

    DEBUG_PRINTF("[BLE] Slot %d: Built packet - Dir=%c Speed=%d Sound=%c | Raw: '%s' (hex: %02X %02X %02X %02X %02X %02X)\n",
        slotIndex, direction, speed, sound, buffer,
        (uint8_t)buffer[0], (uint8_t)buffer[1], (uint8_t)buffer[2],
        (uint8_t)buffer[3], (uint8_t)buffer[4], (uint8_t)buffer[5]);
}

void BLEManager::transmitToTrain(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;
    if (!connections[slotIndex].connected) return;
    if (!g_trainConfigs[slotIndex].assigned) return;

    // Check if BLE client is still connected
    if (connections[slotIndex].client == nullptr || !connections[slotIndex].client->isConnected()) {
        DEBUG_PRINTF("[BLE] Slot %d: Client disconnected, marking as offline\n", slotIndex);
        connections[slotIndex].connected = false;
        if (xSemaphoreTake(stateMutex, portMAX_DELAY)) {
            g_trainStates[slotIndex].connected = false;
            xSemaphoreGive(stateMutex);
        }
        // Update display
        Display::updateTrainSlot(slotIndex);
        return;
    }

    // Build command packet
    char packet[7];
    buildCommandPacket(slotIndex, packet);

    // Transmit to train
    try {
        DEBUG_PRINTF("[BLE TX] Slot %d: Sending to %s...\n", slotIndex,
            g_trainConfigs[slotIndex].address.c_str());

        connections[slotIndex].rxCharacteristic->writeValue((uint8_t*)packet, 6);
        connections[slotIndex].lastTransmit = millis();
        connections[slotIndex].lastSuccessfulTransmit = millis();
        connections[slotIndex].failedTransmitCount = 0;

        DEBUG_PRINTF("[BLE TX] Slot %d: Sent successfully at %lu ms\n",
            slotIndex, millis());
    } catch (...) {
        connections[slotIndex].failedTransmitCount++;
        DEBUG_PRINTF("[BLE ERROR] Failed to transmit to slot %d (failures: %d)\n",
            slotIndex, connections[slotIndex].failedTransmitCount);

        // If we've failed multiple times or it's been too long, mark as disconnected
        unsigned long timeSinceSuccess = millis() - connections[slotIndex].lastSuccessfulTransmit;
        if (connections[slotIndex].failedTransmitCount >= 5 || timeSinceSuccess > 2000) {
            DEBUG_PRINTF("[BLE] Slot %d: Too many failures or timeout, marking as disconnected\n", slotIndex);
            connections[slotIndex].connected = false;
            if (xSemaphoreTake(stateMutex, portMAX_DELAY)) {
                g_trainStates[slotIndex].connected = false;
                xSemaphoreGive(stateMutex);
            }
            // Update display
            Display::updateTrainSlot(slotIndex);
        }
    }
}

void BLEManager::transmitAllTrains() {
    for (int i = 0; i < MAX_TRAINS; i++) {
        transmitToTrain(i);
    }
}

void BLEManager::bleTask(void* parameter) {
    DEBUG_PRINTLN("BLE task running on Core 1");

    const TickType_t transmitInterval = pdMS_TO_TICKS(100);  // 100ms = 10Hz
    TickType_t lastWakeTime = xTaskGetTickCount();

    // Give the system a moment to fully initialize
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Attempt initial reconnection to configured trains
    if (!initialReconnectDone) {
        DEBUG_PRINTLN("BLE task: Scanning for available trains before reconnecting...");

        // Perform a scan to find which trains are actually online
        BLEScanResults results = scanner->start(SCAN_TIME_SECONDS, false);
        int deviceCount = results.getCount();
        DEBUG_PRINTF("BLE task: Scan found %d devices\n", deviceCount);

        // Build a list of online devices by MAC address
        String onlineDevices[deviceCount];
        for (int i = 0; i < deviceCount; i++) {
            BLEAdvertisedDevice device = results.getDevice(i);
            onlineDevices[i] = device.getAddress().toString().c_str();
        }
        scanner->clearResults();

        // Now try to connect only to configured trains that are online
        for (int i = 0; i < MAX_TRAINS; i++) {
            if (g_trainConfigs[i].assigned && !g_trainConfigs[i].address.isEmpty()) {
                if (!connections[i].connected) {
                    // Check if this train was found in the scan
                    bool found = false;
                    for (int j = 0; j < deviceCount; j++) {
                        if (onlineDevices[j].equalsIgnoreCase(g_trainConfigs[i].address)) {
                            found = true;
                            break;
                        }
                    }

                    if (found) {
                        DEBUG_PRINTF("BLE task: Train %d (%s) is online, connecting...\n",
                            i + 1, g_trainConfigs[i].address.c_str());

                        if (connectToTrain(i, g_trainConfigs[i].address)) {
                            DEBUG_PRINTF("BLE task: Connected to train %d\n", i + 1);
                            // Update display to show connection
                            Display::updateTrainSlot(i);
                        } else {
                            DEBUG_PRINTF("BLE task: Failed to connect to train %d\n", i + 1);
                        }

                        // Brief delay between connection attempts
                        vTaskDelay(pdMS_TO_TICKS(500));
                    } else {
                        DEBUG_PRINTF("BLE task: Train %d (%s) not found in scan - skipping\n",
                            i + 1, g_trainConfigs[i].address.c_str());
                    }
                }
            }
        }
        initialReconnectDone = true;
        DEBUG_PRINTLN("BLE task: Initial reconnect complete");
    }

    while (true) {
        // Transmit commands to all connected trains at 10Hz
        transmitAllTrains();

        // Check for disconnected trains and attempt reconnect
        static unsigned long lastReconnectCheck = 0;
        if (millis() - lastReconnectCheck > 5000) {  // Check every 5 seconds
            lastReconnectCheck = millis();

            for (int i = 0; i < MAX_TRAINS; i++) {
                if (g_trainConfigs[i].assigned && !g_trainConfigs[i].address.isEmpty()) {
                    if (!connections[i].connected) {
                        DEBUG_PRINTF("[BLE] Slot %d is configured but disconnected, attempting reconnect...\n", i);

                        // Quick scan to see if this specific train is available
                        BLEScanResults results = scanner->start(1, false);  // 1 second quick scan
                        bool found = false;
                        for (int j = 0; j < results.getCount(); j++) {
                            BLEAdvertisedDevice device = results.getDevice(j);
                            String addr = device.getAddress().toString().c_str();
                            if (addr.equalsIgnoreCase(g_trainConfigs[i].address)) {
                                found = true;
                                break;
                            }
                        }
                        scanner->clearResults();

                        if (found) {
                            DEBUG_PRINTF("[BLE] Slot %d: Train found, reconnecting...\n", i);
                            if (connectToTrain(i, g_trainConfigs[i].address)) {
                                DEBUG_PRINTF("[BLE] Slot %d: Reconnected successfully\n", i);
                                Display::updateTrainSlot(i);
                            }
                        } else {
                            DEBUG_PRINTF("[BLE] Slot %d: Train not found in scan\n", i);
                        }
                    }
                }
            }
        }

        // Wait for next interval
        vTaskDelayUntil(&lastWakeTime, transmitInterval);
    }
}

// BLE Scan Callbacks Implementation
void TrainScanCallbacks::onResult(BLEAdvertisedDevice advertisedDevice) {
    // This is called during active scan for each discovered device
    // Results are processed in startScan() instead
}
