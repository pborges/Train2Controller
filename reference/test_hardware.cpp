#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include "FT6336U.h"

// Pin definitions (from README)
#define TFT_LED_PIN 15
#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8
#define TFT_MOSI 11
#define TFT_MISO 13
#define TFT_SCK 12

#define TOUCH_SDA 6
#define TOUCH_SCL 7
#define TOUCH_RST 16
#define TOUCH_INT 17

#define SD_CS 14

// Configure LovyanGFX for ST7796
class LGFX : public lgfx::LGFX_Device
{
    lgfx::Panel_ST7796 _panel_instance;
    lgfx::Bus_SPI _bus_instance;

public:
    LGFX()
    {
        {
            auto cfg = _bus_instance.config();
            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 40000000;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = TFT_SCK;
            cfg.pin_mosi = TFT_MOSI;
            cfg.pin_miso = TFT_MISO;
            cfg.pin_dc = TFT_DC;
            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }

        {
            auto cfg = _panel_instance.config();
            cfg.pin_cs = TFT_CS;
            cfg.pin_rst = TFT_RST;
            cfg.pin_busy = -1;
            cfg.panel_width = 320;
            cfg.panel_height = 480;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = false;
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = true;
            _panel_instance.config(cfg);
        }

        setPanel(&_panel_instance);
    }
};

LGFX tft;
FT6336U touch(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT, true);  // true = landscape mode

bool testSDCard() {
    Serial.println("\n=== SD Card Test ===");

    // Initialize SD CS pin (must be HIGH when not selected)
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);
    delay(10);

    // Try different SPI frequencies
    uint32_t frequencies[] = {4000000, 8000000, 10000000, 16000000, 20000000, 25000000};
    int numFreqs = sizeof(frequencies) / sizeof(frequencies[0]);

    bool initSuccess = false;
    uint32_t workingFreq = 0;

    for (int i = 0; i < numFreqs; i++) {
        Serial.printf("\nTrying SD card at %d Hz on CS pin %d...\n", frequencies[i], SD_CS);

        // Configure SPI with specific frequency
        SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI);

        if (SD.begin(SD_CS, SPI, frequencies[i])) {
            Serial.printf("SUCCESS: SD card initialized at %d Hz\n", frequencies[i]);
            initSuccess = true;
            workingFreq = frequencies[i];
            break;
        } else {
            Serial.printf("FAILED at %d Hz\n", frequencies[i]);
            SD.end();
        }
    }

    if (!initSuccess) {
        Serial.println("\nERROR: SD card initialization failed at all frequencies!");
        return false;
    }

    Serial.printf("\nSD card working at %d Hz\n", workingFreq);

    // Get card info
    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("ERROR: No SD card attached");
        return false;
    }

    Serial.print("SD Card Type: ");
    if (cardType == CARD_MMC) {
        Serial.println("MMC");
    } else if (cardType == CARD_SD) {
        Serial.println("SDSC");
    } else if (cardType == CARD_SDHC) {
        Serial.println("SDHC");
    } else {
        Serial.println("UNKNOWN");
    }

    uint64_t cardSize = SD.cardSize() / (1024 * 1024);
    Serial.printf("SD Card Size: %lluMB\n", cardSize);

    // Write test
    const char* testFile = "/test.txt";
    const char* testContent = "Hello World from ESP32-S3!";

    Serial.printf("Writing to %s...\n", testFile);
    File file = SD.open(testFile, FILE_WRITE);
    if (!file) {
        Serial.println("ERROR: Failed to open file for writing");
        return false;
    }

    size_t bytesWritten = file.println(testContent);
    file.close();
    Serial.printf("Wrote %d bytes\n", bytesWritten);

    // Read test
    Serial.printf("Reading from %s...\n", testFile);
    file = SD.open(testFile, FILE_READ);
    if (!file) {
        Serial.println("ERROR: Failed to open file for reading");
        return false;
    }

    String readContent = file.readString();
    file.close();
    readContent.trim();

    Serial.printf("Read: '%s'\n", readContent.c_str());

    // Verify
    if (readContent == testContent) {
        Serial.println("SUCCESS: Write/Read test passed!");
        return true;
    } else {
        Serial.println("ERROR: Content mismatch!");
        Serial.printf("Expected: '%s'\n", testContent);
        Serial.printf("Got: '%s'\n", readContent.c_str());
        return false;
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n=== ST7796S LCD + FT6336U Touch Test ===");
    Serial.println("Initializing...");

    // Initialize backlight
    pinMode(TFT_LED_PIN, OUTPUT);
    digitalWrite(TFT_LED_PIN, LOW);
    Serial.println("Backlight pin configured");

    // Initialize display
    Serial.println("Initializing TFT display...");
    tft.init();
    tft.setRotation(1);  // Landscape mode
    Serial.println("TFT init complete");

    tft.fillScreen(TFT_BLACK);
    Serial.println("Screen cleared");

    // Turn on backlight
    digitalWrite(TFT_LED_PIN, HIGH);
    Serial.println("Backlight ON");

    Serial.printf("Display size: %d x %d\n", tft.width(), tft.height());

    // Initialize touch controller
    if (!touch.begin()) {
        Serial.println("ERROR: Touch controller initialization failed!");
    }

    // Test SD card
    bool sdSuccess = testSDCard();

    // Draw Hello World screen
    tft.fillScreen(TFT_NAVY);

    // Draw header
    tft.fillRect(0, 0, tft.width(), 60, TFT_BLUE);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(3);
    tft.setCursor(100, 20);
    tft.println("ST7796S + FT6336U Test");

    // Draw Hello World message
    tft.setTextColor(TFT_YELLOW);
    tft.setTextSize(5);
    tft.setCursor(80, tft.height()/2 - 40);
    tft.println("Hello World!");

    // Draw instructions
    tft.setTextColor(TFT_GREEN);
    tft.setTextSize(2);
    tft.setCursor(50, tft.height()/2 + 40);
    tft.println("Touch the screen to test");

    // Draw SD card status
    tft.setTextSize(2);
    tft.setCursor(20, tft.height()/2 + 80);
    if (sdSuccess) {
        tft.setTextColor(TFT_GREEN);
        tft.println("SD Card: OK");
    } else {
        tft.setTextColor(TFT_RED);
        tft.println("SD Card: FAILED");
    }

    // Draw status area
    tft.fillRect(0, tft.height() - 60, tft.width(), 60, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(80, tft.height() - 40);
    tft.println("Ready - Waiting for touch...");

    Serial.println("Setup complete!");
}

void loop() {
    static unsigned long lastTouchTime = 0;
    static bool wasTouched = false;
    static bool sdCardStatus = false;
    static bool firstLoop = true;

    // Store SD status on first loop
    if (firstLoop) {
        sdCardStatus = SD.cardType() != CARD_NONE;
        firstLoop = false;
    }

    FT6336U::TouchPoint tp = touch.read();

    if (tp.count > 0) {
        // Only update display every 50ms to avoid flickering
        if (millis() - lastTouchTime > 50 || !wasTouched) {
            // Update status area
            tft.fillRect(0, tft.height() - 60, tft.width(), 60, TFT_DARKGREEN);
            tft.setTextColor(TFT_WHITE);
            tft.setTextSize(2);
            tft.setCursor(20, tft.height() - 40);

            char buffer[64];
            snprintf(buffer, sizeof(buffer), "Touch at X:%d Y:%d", tp.x, tp.y);
            tft.println(buffer);

            Serial.printf("Touch: X=%d, Y=%d\n", tp.x, tp.y);
            lastTouchTime = millis();
        }

        // Always draw circle immediately for responsiveness
        tft.fillCircle(tp.x, tp.y, 5, TFT_RED);
        wasTouched = true;
    } else {
        if (wasTouched) {
            wasTouched = false;
        }

        static unsigned long lastUpdate = 0;
        if (millis() - lastUpdate > 2000) {
            // Redraw main area
            tft.fillRect(0, 60, tft.width(), tft.height() - 120, TFT_NAVY);

            tft.setTextColor(TFT_YELLOW);
            tft.setTextSize(5);
            tft.setCursor(80, tft.height()/2 - 40);
            tft.println("Hello World!");

            tft.setTextColor(TFT_GREEN);
            tft.setTextSize(2);
            tft.setCursor(50, tft.height()/2 + 40);
            tft.println("Touch the screen to test");

            // Redraw SD card status
            tft.setTextSize(2);
            tft.setCursor(20, tft.height()/2 + 80);
            if (sdCardStatus) {
                tft.setTextColor(TFT_GREEN);
                tft.println("SD Card: OK");
            } else {
                tft.setTextColor(TFT_RED);
                tft.println("SD Card: FAILED");
            }

            // Reset status
            tft.fillRect(0, tft.height() - 60, tft.width(), 60, TFT_DARKGREY);
            tft.setTextColor(TFT_WHITE);
            tft.setTextSize(2);
            tft.setCursor(80, tft.height() - 40);
            tft.println("Ready - Waiting for touch...");

            lastUpdate = millis();
        }
    }

    // Minimal delay for fast polling
    delay(1);
}
