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

    // Redraw dividers since fillRect in drawTrainColumn erases them
    drawDividers();
}

void Display::updateTrainSpeed(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;

    TrainState& state = g_trainStates[slotIndex];
    TrainConfig& config = g_trainConfigs[slotIndex];

    // Only update if assigned
    if (!config.assigned) return;

    // Calculate column position
    int availableWidth = tft.width() - (BORDER_WIDTH * 2);
    int columnWidth = availableWidth / MAX_TRAINS;
    int x = BORDER_WIDTH + (slotIndex * columnWidth);
    int y = TRAIN_SECTION_Y;

    // Calculate speed text position (same as in drawTrainColumn)
    int nameBarHeight = 16;
    int textY = y + nameBarHeight + 5;

    // Clear speed area (text size 3 = ~21px high, 3 digits = ~72px wide)
    int speedX = x + 10;
    int speedY = textY;
    int speedWidth = 72;  // 3 digits at size 3 (12px per char * 2 * 3 chars)
    int speedHeight = 30;

    tft.fillRect(speedX, speedY, speedWidth, speedHeight, COLOR_BACKGROUND);

    // Redraw speed (map 0-99 internal to 0-100 display)
    tft.setTextSize(3);
    tft.setTextColor(COLOR_TEXT_PRIMARY);
    tft.setCursor(speedX, speedY);
    int displaySpeed = map(state.speed, 0, 99, 0, 100);
    tft.print(displaySpeed);
}

void Display::updateTrainButtons(int slotIndex) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;

    TrainState& state = g_trainStates[slotIndex];
    TrainConfig& config = g_trainConfigs[slotIndex];

    // Only update if assigned
    if (!config.assigned) return;

    // Calculate column position
    int availableWidth = tft.width() - (BORDER_WIDTH * 2);
    int columnWidth = availableWidth / MAX_TRAINS;
    int x = BORDER_WIDTH + (slotIndex * columnWidth);
    int y = TRAIN_SECTION_Y;

    // Calculate button positions (same as in drawTrainColumn)
    int nameBarHeight = 16;
    int lineHeight = 25;
    int textY = y + nameBarHeight + 5;

    // Skip speed (30px) and direction (lineHeight + 5)
    textY += 30;                  // Speed height
    textY += lineHeight + 5;      // Direction height

    int buttonX = x + 10;
    int button1Y = textY;
    int button2Y = textY + lineHeight;

    // Clear button area (full width to handle variable text length)
    int buttonWidth = columnWidth - 20;  // Account for margins
    int buttonHeight = lineHeight * 2;   // Both buttons
    tft.fillRect(buttonX, button1Y, buttonWidth, buttonHeight, COLOR_BACKGROUND);

    // Redraw Button 1
    tft.setTextSize(1);
    tft.setTextColor(state.button1Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(buttonX, button1Y);
    tft.print("[1] ");
    tft.print(config.getButtonLabel(config.button1Command));

    // Redraw Button 2
    tft.setTextColor(state.button2Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(buttonX, button2Y);
    tft.print("[2] ");
    tft.print(config.getButtonLabel(config.button2Command));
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

bool Display::showConfirmation(const String& message) {
    // This is now handled by TouchHandler::showUnassignConfirmation()
    // Kept for future use if needed
    return false;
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
    tft.println("Phase 3: BLE Communication");
}

void Display::drawTrainColumn(int slotIndex, int x, int y, int width, int height) {
    TrainConfig& config = g_trainConfigs[slotIndex];
    TrainState& state = g_trainStates[slotIndex];

    // Clear column area
    tft.fillRect(x, y, width, height, COLOR_BACKGROUND);

    int textY = y + 3;  // Minimal top padding
    int lineHeight = 25;
    int nameBarHeight = 16;

    int barWidth = width;
    // For the last column, extend to cover the gap with the border
    if (slotIndex == MAX_TRAINS - 1) {
        barWidth = tft.width() - x - BORDER_WIDTH;
    }

    if (!config.assigned) {
        // Not assigned - show centered message (no status bar)
        tft.setTextSize(2);
        tft.setTextColor(COLOR_TEXT_SECONDARY);

        // Center each word in the column
        int centerX = x + (width / 2);

        // "Click" - 5 chars * 12px/char = 60px wide
        tft.setCursor(centerX - 30, y + 80);
        tft.println("Click");

        // "to" - 2 chars * 12px/char = 24px wide
        tft.setCursor(centerX - 12, y + 105);
        tft.println("to");

        // "assign" - 6 chars * 12px/char = 72px wide
        tft.setCursor(centerX - 36, y + 130);
        tft.println("assign");

        return;
    }

    // Train is assigned - draw connection status bar
    uint16_t statusColor = state.connected ? TFT_DARKGREEN : TFT_MAROON;
    tft.fillRect(x, y + 1, barWidth, nameBarHeight, statusColor);

    // Train name text on the status bar
    tft.setTextSize(1);
    tft.setTextColor(COLOR_TEXT_PRIMARY);
    tft.setCursor(x + 5, textY);  // Small cursor indent for readability

    // Truncate name if too long
    String displayName = config.name;
    if (displayName.length() > 20) {
        displayName = displayName.substring(0, 20);
    }
    tft.print(displayName);

    // Position below the name bar + white border
    textY = y + nameBarHeight + 5;

    // Speed (map 0-99 internal to 0-100 display)
    tft.setTextSize(3);
    tft.setTextColor(COLOR_TEXT_PRIMARY);
    tft.setCursor(x + 10, textY);
    int displaySpeed = map(state.speed, 0, 99, 0, 100);
    tft.print(displaySpeed);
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
    tft.print(config.getButtonLabel(config.button1Command));
    textY += lineHeight;

    // Button 2
    tft.setTextColor(state.button2Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(x + 10, textY);
    tft.print("[2] ");
    tft.print(config.getButtonLabel(config.button2Command));

    // Bottom buttons: Connect/Disconnect full width on top, Config/Unassign split on bottom
    int connectButtonHeight = 50;  // Tall button for easier touch
    int bottomButtonHeight = 50;   // Tall buttons for easier touch
    int buttonWidth = (width - 15) / 2;  // Two buttons with gap for bottom row
    int buttonGap = 5;
    int topButtonY = y + height - connectButtonHeight - bottomButtonHeight - 10;
    int bottomButtonY = y + height - bottomButtonHeight - 5;

    // Connect/Disconnect button (top row, full width)
    int fullButtonWidth = width - 10;  // Full width minus margins
    if (state.connected) {
        // Disconnect button (red, full width)
        tft.fillRoundRect(x + 5, topButtonY, fullButtonWidth, connectButtonHeight, 4, TFT_MAROON);
        tft.setTextSize(2);
        tft.setTextColor(TFT_WHITE);
        // "Disconnect" = 10 chars * 12px = 120px wide at text size 2
        tft.setCursor(x + 5 + (fullButtonWidth / 2) - 60, topButtonY + 18);
        tft.print("Disconnect");
    } else {
        // Connect button (green, full width)
        tft.fillRoundRect(x + 5, topButtonY, fullButtonWidth, connectButtonHeight, 4, TFT_DARKGREEN);
        tft.setTextSize(2);
        tft.setTextColor(TFT_WHITE);
        // "Connect" = 7 chars * 12px = 84px wide at text size 2
        tft.setCursor(x + 5 + (fullButtonWidth / 2) - 42, topButtonY + 18);
        tft.print("Connect");
    }

    // Config button (bottom left)
    tft.fillRoundRect(x + 5, bottomButtonY, buttonWidth, bottomButtonHeight, 4, COLOR_CONFIG_BUTTON);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE);
    // "Config" = 6 chars * 6px = 36px wide at text size 1
    tft.setCursor(x + 5 + (buttonWidth / 2) - 18, bottomButtonY + 21);
    tft.print("Config");

    // Unassign button (bottom right)
    tft.fillRoundRect(x + 10 + buttonWidth, bottomButtonY, buttonWidth, bottomButtonHeight, 4, COLOR_UNASSIGN_BUTTON);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE);
    // "Unassign" = 8 chars * 6px = 48px wide at text size 1
    tft.setCursor(x + 10 + buttonWidth + (buttonWidth / 2) - 24, bottomButtonY + 21);
    tft.print("Unassign");
}

void Display::drawDividers() {
    // Vertical dividers between train columns (white)
    int availableWidth = tft.width() - (BORDER_WIDTH * 2);
    int columnWidth = availableWidth / MAX_TRAINS;

    for (int i = 1; i < MAX_TRAINS; i++) {
        int x = BORDER_WIDTH + (i * columnWidth);
        tft.drawFastVLine(x, TRAIN_SECTION_Y,
                         tft.height() - TRAIN_SECTION_Y - BORDER_WIDTH, TFT_WHITE);
    }
}
