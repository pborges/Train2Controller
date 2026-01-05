#include "Display.h"

LGFX Display::tft;

bool Display::begin() {
    Serial.println("Initializing display...");

    // Initialize backlight
    pinMode(TFT_LED_PIN, OUTPUT);
    digitalWrite(TFT_LED_PIN, LOW);

    // Initialize display
    tft.init();
    tft.setRotation(1);  // Landscape mode (480x320)
    tft.fillScreen(COLOR_BACKGROUND);

    // Turn on backlight
    digitalWrite(TFT_LED_PIN, HIGH);

    Serial.printf("Display initialized: %d x %d\n", tft.width(), tft.height());
    return true;
}

void Display::showBootScreen() {
    tft.fillScreen(TFT_NAVY);

    // Draw title
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(3);
    tft.setCursor(50, 100);
    tft.println("Train2 Controller");

    // Draw version
    tft.setTextSize(4);
    tft.setCursor(200, 150);
    tft.print("v");
    tft.println(VERSION);

    // Draw loading message
    tft.setTextSize(2);
    tft.setTextColor(TFT_LIGHTGREY);
    tft.setCursor(160, 220);
    tft.println("Initializing...");
}

void Display::showMainUI() {
    tft.fillScreen(COLOR_BACKGROUND);

    // Draw E-STOP border (green = normal)
    drawBorder(g_eStopActive ? COLOR_ESTOP_ACTIVE : COLOR_ESTOP_NORMAL);

    // Draw header section
    drawHeader();

    // Draw all train slots
    updateAllTrainSlots();

    // Draw dividers AFTER train slots so they don't get overwritten
    drawDividers();
}

void Display::updateEStopBorder() {
    drawBorder(g_eStopActive ? COLOR_ESTOP_ACTIVE : COLOR_ESTOP_NORMAL);
}

void Display::updateTrainSlot(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;

    // Calculate column width accounting for borders
    int availableWidth = tft.width() - (BORDER_WIDTH * 2);
    int columnWidth = availableWidth / MAX_TRAINS;

    int x = BORDER_WIDTH + (slotIndex * columnWidth);
    int y = TRAIN_SECTION_Y;
    int width = columnWidth;
    int height = tft.height() - TRAIN_SECTION_Y - BORDER_WIDTH;

    drawTrainColumn(slotIndex, x, y, width, height);
}

void Display::updateAllTrainSlots() {
    for (int i = 0; i < MAX_TRAINS; i++) {
        updateTrainSlot(i);
    }
}

void Display::showMessage(const String& message, uint16_t color) {
    // Display message in center of screen (temporary overlay)
    int msgWidth = message.length() * 12;  // Approximate width
    int msgHeight = 40;
    int x = (tft.width() - msgWidth) / 2;
    int y = (tft.height() - msgHeight) / 2;

    // Draw background box
    tft.fillRect(x - 10, y - 10, msgWidth + 20, msgHeight + 20, TFT_DARKGREY);
    tft.drawRect(x - 10, y - 10, msgWidth + 20, msgHeight + 20, TFT_WHITE);

    // Draw message
    tft.setTextColor(color);
    tft.setTextSize(2);
    tft.setCursor(x, y);
    tft.println(message);
}

void Display::drawBorder(uint16_t color) {
    // Top border
    tft.fillRect(0, 0, tft.width(), BORDER_WIDTH, color);
    // Bottom border
    tft.fillRect(0, tft.height() - BORDER_WIDTH, tft.width(), BORDER_WIDTH, color);
    // Left border
    tft.fillRect(0, 0, BORDER_WIDTH, tft.height(), color);
    // Right border
    tft.fillRect(tft.width() - BORDER_WIDTH, 0, BORDER_WIDTH, tft.height(), color);
}

void Display::drawHeader() {
    int headerY = BORDER_WIDTH;
    int headerHeight = HEADER_HEIGHT;

    // Draw header background
    tft.fillRect(BORDER_WIDTH, headerY, tft.width() - (BORDER_WIDTH * 2), headerHeight, COLOR_HEADER);

    // Draw title
    tft.setTextColor(COLOR_TEXT_PRIMARY);
    tft.setTextSize(2);
    tft.setCursor(BORDER_WIDTH + 10, headerY + 10);
    tft.print("Train2 Controller v");
    tft.println(VERSION);

    // Draw status
    tft.setTextSize(1);
    tft.setTextColor(COLOR_TEXT_SECONDARY);
    tft.setCursor(BORDER_WIDTH + 10, headerY + 35);
    tft.println("Phase 1: UI Framework");
}

void Display::drawTrainColumn(int slotIndex, int x, int y, int width, int height) {
    TrainConfig& config = g_trainConfigs[slotIndex];
    TrainState& state = g_trainStates[slotIndex];

    // Clear column area
    tft.fillRect(x, y, width, height, COLOR_BACKGROUND);

    int textY = y + 10;
    int lineHeight = 25;

    // Train name (smaller font)
    tft.setTextSize(1);
    tft.setTextColor(config.assigned ? COLOR_TEXT_PRIMARY : COLOR_TEXT_SECONDARY);
    tft.setCursor(x + 10, textY);
    if (config.assigned) {
        // Truncate name if too long
        String displayName = config.name;
        if (displayName.length() > 20) {
            displayName = displayName.substring(0, 20);
        }
        tft.print(displayName);
    } else {
        tft.print("Not Assigned");
    }

    if (config.assigned) {
        textY += 20;

        // Speed
        tft.setTextSize(3);
        tft.setTextColor(COLOR_TEXT_PRIMARY);
        tft.setCursor(x + 10, textY);
        tft.print(state.speed);
        textY += 30;

        // Direction (no "Dir:" label)
        tft.setTextSize(2);
        tft.setTextColor(state.direction == 'F' ? TFT_GREEN : TFT_ORANGE);
        tft.setCursor(x + 10, textY);
        tft.print(state.direction == 'F' ? "FWD" : "REV");
        textY += lineHeight + 5;

        // Button 1
        tft.setTextSize(1);
        tft.setTextColor(state.button1Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
        tft.setCursor(x + 10, textY);
        tft.print("[1] ");
        tft.print(config.button1.label);
        textY += lineHeight;

        // Button 2
        tft.setTextColor(state.button2Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
        tft.setCursor(x + 10, textY);
        tft.print("[2] ");
        tft.print(config.button2.label);
    } else {
        // Show tap to assign message
        textY += lineHeight + 10;
        tft.setTextSize(1);
        tft.setTextColor(COLOR_TEXT_SECONDARY);
        tft.setCursor(x + 10, textY);
        tft.print("Tap to assign");
    }
}

void Display::drawDividers() {
    // Horizontal divider between header and train section
    tft.drawFastHLine(BORDER_WIDTH, HEADER_HEIGHT + BORDER_WIDTH,
                      tft.width() - (BORDER_WIDTH * 2), COLOR_DIVIDER);

    // Vertical dividers between train columns (white)
    int availableWidth = tft.width() - (BORDER_WIDTH * 2);
    int columnWidth = availableWidth / MAX_TRAINS;

    for (int i = 1; i < MAX_TRAINS; i++) {
        int x = BORDER_WIDTH + (i * columnWidth);
        tft.drawFastVLine(x, TRAIN_SECTION_Y,
                         tft.height() - TRAIN_SECTION_Y - BORDER_WIDTH, TFT_WHITE);
    }
}
