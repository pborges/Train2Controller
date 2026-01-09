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

    int buttonMargin = 10;
    int buttonX = x + buttonMargin;
    int button1Y = textY;

    int controlWidth = columnWidth - (buttonMargin * 2);
    int segmentWidth = controlWidth / 4;
    int segmentHeight = segmentWidth;

    // Clear button area (need more height for two-line buttons with larger controls)
    int buttonWidth = columnWidth - 20;
    int buttonHeight = (12 + segmentHeight + 5) * 2;  // Both buttons
    tft.fillRect(buttonX, button1Y, buttonWidth, buttonHeight, COLOR_BACKGROUND);

    // Button 1 - Two line format
    // Button 1 Label (line 1)
    tft.setTextSize(1);
    tft.setTextColor(state.button1Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(buttonX, button1Y);
    tft.print(config.getButtonLabel(config.button1Command));

    // Button 1 Controls (line 2) - Four equal segments
    int controlY = button1Y + 12;
    char btn1Type = config.button1Command.length() >= 1 ? config.button1Command[0] : 'S';
    char btn1Num = config.button1Command.length() >= 2 ? config.button1Command[1] : '1';

    int segmentX = buttonX;

    // Segment 1: S/F Type button
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn1Type);
    segmentX += segmentWidth;

    // Segment 2: Left arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print("<");
    segmentX += segmentWidth;

    // Segment 3: Number display
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn1Num);
    segmentX += segmentWidth;

    // Segment 4: Right arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(">");

    // Button 2 - Two line format
    int button2Y = button1Y + 12 + segmentHeight + 5;

    // Button 2 Label (line 1)
    tft.setTextSize(1);
    tft.setTextColor(state.button2Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(buttonX, button2Y);
    tft.print(config.getButtonLabel(config.button2Command));

    // Button 2 Controls (line 2) - Four equal segments
    controlY = button2Y + 12;
    char btn2Type = config.button2Command.length() >= 1 ? config.button2Command[0] : 'S';
    char btn2Num = config.button2Command.length() >= 2 ? config.button2Command[1] : '1';

    segmentX = buttonX;

    // Segment 1: S/F Type button
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn2Type);
    segmentX += segmentWidth;

    // Segment 2: Left arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print("<");
    segmentX += segmentWidth;

    // Segment 3: Number display
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn2Num);
    segmentX += segmentWidth;

    // Segment 4: Right arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(">");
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

    // Button 1 - Two line format
    int buttonMargin = 10;
    int button1Y = textY;
    int controlWidth = width - (buttonMargin * 2);  // Available width for controls
    int segmentWidth = controlWidth / 4;  // Each segment gets 1/4 of width
    int segmentHeight = segmentWidth;  // Make them square

    // Button 1 Label (line 1)
    tft.setTextSize(1);
    tft.setTextColor(state.button1Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(x + buttonMargin, button1Y);
    tft.print(config.getButtonLabel(config.button1Command));

    // Button 1 Controls (line 2) - Four equal segments
    int controlY = button1Y + 12;  // Move to next line
    char btn1Type = config.button1Command.length() >= 1 ? config.button1Command[0] : 'S';
    char btn1Num = config.button1Command.length() >= 2 ? config.button1Command[1] : '1';

    int segmentX = x + buttonMargin;

    // Segment 1: S/F Type button
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn1Type);
    segmentX += segmentWidth;

    // Segment 2: Left arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print("<");
    segmentX += segmentWidth;

    // Segment 3: Number display
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn1Num);
    segmentX += segmentWidth;

    // Segment 4: Right arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(">");

    textY += 12 + segmentHeight + 5;  // Extra space for two-line button

    // Button 2 - Two line format
    int button2Y = textY;

    // Button 2 Label (line 1)
    tft.setTextSize(1);
    tft.setTextColor(state.button2Active ? COLOR_BUTTON_ACTIVE : COLOR_TEXT_SECONDARY);
    tft.setCursor(x + buttonMargin, button2Y);
    tft.print(config.getButtonLabel(config.button2Command));

    // Button 2 Controls (line 2) - Four equal segments
    controlY = button2Y + 12;
    char btn2Type = config.button2Command.length() >= 1 ? config.button2Command[0] : 'S';
    char btn2Num = config.button2Command.length() >= 2 ? config.button2Command[1] : '1';

    segmentX = x + buttonMargin;

    // Segment 1: S/F Type button
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn2Type);
    segmentX += segmentWidth;

    // Segment 2: Left arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print("<");
    segmentX += segmentWidth;

    // Segment 3: Number display
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_DARKGREY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(btn2Num);
    segmentX += segmentWidth;

    // Segment 4: Right arrow
    tft.fillRoundRect(segmentX, controlY, segmentWidth - 2, segmentHeight, 4, TFT_NAVY);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(segmentX + (segmentWidth / 2) - 6, controlY + (segmentHeight / 2) - 8);
    tft.print(">");

    // Bottom buttons: Connect/Disconnect (2/3 width) and Unassign trash icon (1/3 width)
    int bottomButtonHeight = 50;   // Tall button for easier touch
    int bottomButtonY = y + height - bottomButtonHeight - 5;
    int connectButtonWidth = ((width - 15) * 2) / 3;  // 2/3 of available width
    int unassignButtonWidth = (width - 15) - connectButtonWidth;  // Remaining 1/3

    // Connect/Disconnect button (left 2/3)
    if (state.connected) {
        // Disconnect button (red)
        tft.fillRoundRect(x + 5, bottomButtonY, connectButtonWidth, bottomButtonHeight, 4, TFT_MAROON);
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        // "Disconnect" = 10 chars * 6px = 60px wide at text size 1
        tft.setCursor(x + 5 + (connectButtonWidth / 2) - 30, bottomButtonY + 21);
        tft.print("Disconnect");
    } else {
        // Connect button (green)
        tft.fillRoundRect(x + 5, bottomButtonY, connectButtonWidth, bottomButtonHeight, 4, TFT_DARKGREEN);
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        // "Connect" = 7 chars * 6px = 42px wide at text size 1
        tft.setCursor(x + 5 + (connectButtonWidth / 2) - 21, bottomButtonY + 21);
        tft.print("Connect");
    }

    // Unassign button with trash can icon (right 1/3)
    int unassignButtonX = x + 10 + connectButtonWidth;
    tft.fillRoundRect(unassignButtonX, bottomButtonY, unassignButtonWidth, bottomButtonHeight, 4, COLOR_UNASSIGN_BUTTON);

    // Draw trash can icon (centered in button)
    int iconCenterX = unassignButtonX + (unassignButtonWidth / 2);
    int iconCenterY = bottomButtonY + (bottomButtonHeight / 2);

    // Trash can body (rectangle)
    int canWidth = 16;
    int canHeight = 20;
    int canX = iconCenterX - (canWidth / 2);
    int canY = iconCenterY - (canHeight / 2) + 3;
    tft.fillRect(canX, canY, canWidth, canHeight, TFT_WHITE);

    // Trash can lid (wider rectangle on top)
    int lidWidth = 20;
    int lidHeight = 3;
    int lidX = iconCenterX - (lidWidth / 2);
    int lidY = canY - lidHeight - 1;
    tft.fillRect(lidX, lidY, lidWidth, lidHeight, TFT_WHITE);

    // Lid handle (small rectangle on top of lid)
    int handleWidth = 8;
    int handleHeight = 2;
    int handleX = iconCenterX - (handleWidth / 2);
    int handleY = lidY - handleHeight - 1;
    tft.fillRect(handleX, handleY, handleWidth, handleHeight, TFT_WHITE);

    // Vertical lines inside can (to show it's hollow)
    tft.drawFastVLine(canX + 4, canY + 2, canHeight - 4, TFT_MAROON);
    tft.drawFastVLine(canX + 8, canY + 2, canHeight - 4, TFT_MAROON);
    tft.drawFastVLine(canX + 12, canY + 2, canHeight - 4, TFT_MAROON);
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
