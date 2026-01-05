#include <Arduino.h>
#include <LovyanGFX.hpp>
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
