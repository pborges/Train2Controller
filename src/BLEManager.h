#ifndef BLEMANAGER_H
#define BLEMANAGER_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "TrainData.h"

// Nordic UART Service UUIDs
#define NUS_SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_CHARACTERISTIC_TX   "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"  // Train → Controller
#define NUS_CHARACTERISTIC_RX   "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"  // Controller → Train

// BLE scan settings
#define SCAN_TIME_SECONDS 3
#define MAX_SCAN_RESULTS 20

// Train connection structure
struct TrainConnection {
    BLEClient* client;
    BLERemoteCharacteristic* rxCharacteristic;
    BLERemoteCharacteristic* txCharacteristic;
    bool connected;
    String address;
    unsigned long lastTransmit;
    unsigned long lastSuccessfulTransmit;
    int failedTransmitCount;
};

// Scan result structure
struct ScanResult {
    String name;
    String address;
    int rssi;
};

class BLEManager {
public:
    static bool begin();
    static void startBLETask();

    // Scanning
    static bool startScan();
    static bool isScanActive();
    static int getScanResultCount();
    static ScanResult getScanResult(int index);
    static void clearScanResults();

    // Connection management
    static bool connectToTrain(int slotIndex, const String& address);
    static void disconnectTrain(int slotIndex);
    static bool isTrainConnected(int slotIndex);

    // BLE task (runs on Core 1)
    static void bleTask(void* parameter);

private:
    static TrainConnection connections[MAX_TRAINS];
    static SemaphoreHandle_t stateMutex;
    static TaskHandle_t bleTaskHandle;

    static BLEScan* scanner;
    static bool scanActive;
    static ScanResult scanResults[MAX_SCAN_RESULTS];
    static int scanResultCount;
    static bool initialReconnectDone;

    static void buildCommandPacket(int slotIndex, char* buffer);
    static void transmitToTrain(int slotIndex);
    static void transmitAllTrains();
};

// BLE Scan callbacks
class TrainScanCallbacks : public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice);
};

#endif // BLEMANAGER_H
