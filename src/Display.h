#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "TrainData.h"

// Pin definitions
#define TFT_LED_PIN 15
#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8
#define TFT_MOSI 11
#define TFT_MISO 13
#define TFT_SCK 12

// Layout constants
#define BORDER_WIDTH 5
#define HEADER_HEIGHT 60
#define STATUS_HEIGHT 40
#define TRAIN_SECTION_Y 65  // HEADER_HEIGHT + BORDER_WIDTH (no gap)

// Colors
#define COLOR_ESTOP_ACTIVE TFT_RED
#define COLOR_ESTOP_NORMAL TFT_GREEN
#define COLOR_BACKGROUND TFT_BLACK
#define COLOR_HEADER TFT_DARKGREY
#define COLOR_TEXT_PRIMARY TFT_WHITE
#define COLOR_TEXT_SECONDARY TFT_LIGHTGREY
#define COLOR_DIVIDER TFT_DARKGREY
#define COLOR_BUTTON_ACTIVE TFT_YELLOW
#define COLOR_BUTTON_INACTIVE TFT_DARKGREY
#define COLOR_CONFIG_BUTTON TFT_NAVY
#define COLOR_UNASSIGN_BUTTON TFT_MAROON

// LovyanGFX configuration for ST7796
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

class Display {
public:
    static bool begin();
    static void showBootScreen();
    static void showMainUI();
    static void updateEStopBorder();
    static void updateTrainSlot(int slotIndex);
    static void updateTrainSpeed(int slotIndex);    // Fast update for speed only
    static void updateTrainButtons(int slotIndex);  // Fast update for buttons only
    static void updateAllTrainSlots();
    static void showMessage(const String& message, uint16_t color = TFT_WHITE);
    static bool showConfirmation(const String& message);

    static LGFX* getTFT() { return &tft; }

private:
    static LGFX tft;
    static void drawBorder(uint16_t color);
    static void drawHeader();
    static void drawTrainColumn(int slotIndex, int x, int y, int width, int height);
    static void drawDividers();
};

#endif // DISPLAY_H
