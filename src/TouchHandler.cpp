#include "TouchHandler.h"
#include "Display.h"
#include "Config.h"

#define BORDER_WIDTH 5
#define TRAIN_SECTION_Y 65

FT6336U TouchHandler::touch(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT, true);
unsigned long TouchHandler::lastTouchTime = 0;
TouchRegion TouchHandler::currentRegion = REGION_NONE;
bool TouchHandler::wasTouched = false;

bool TouchHandler::begin() {
    Serial.println("Initializing touch controller...");

    if (!touch.begin()) {
        Serial.println("ERROR: Touch controller initialization failed!");
        return false;
    }

    Serial.printf("Touch controller initialized (Chip ID: 0x%02X)\n", touch.getChipID());
    return true;
}

void TouchHandler::update() {
    FT6336U::TouchPoint tp = touch.read();

    if (tp.count > 0) {
        // Touch detected
        if (!wasTouched || (millis() - lastTouchTime > 200)) {  // Debounce 200ms
            TouchRegion region = mapCoordinateToRegion(tp.x, tp.y);

            if (region != currentRegion) {
                currentRegion = region;
                handleRegionTouch(region);
                lastTouchTime = millis();
            }
        }
        wasTouched = true;
    } else {
        // No touch
        if (wasTouched) {
            currentRegion = REGION_NONE;
            wasTouched = false;
        }
    }
}

TouchRegion TouchHandler::getTouchedRegion() {
    return currentRegion;
}

TouchRegion TouchHandler::mapCoordinateToRegion(uint16_t x, uint16_t y) {
    // Display is 480x320 in landscape mode
    // Header: y < 65
    // Train sections: y >= 65, divided into 3 columns

    if (y < TRAIN_SECTION_Y) {
        return REGION_HEADER;
    }

    // Calculate which train column (accounting for borders)
    int availableWidth = 480 - (BORDER_WIDTH * 2);  // Total width minus borders
    int columnWidth = availableWidth / MAX_TRAINS;
    int adjustedX = x - BORDER_WIDTH;  // Subtract left border

    if (adjustedX < 0) return REGION_NONE;

    int column = adjustedX / columnWidth;

    if (column >= 0 && column < MAX_TRAINS) {
        // Check if touch is in button area (bottom 40px of train section)
        int trainSectionHeight = 320 - TRAIN_SECTION_Y - BORDER_WIDTH;
        int buttonAreaY = TRAIN_SECTION_Y + trainSectionHeight - 40;

        if (y >= buttonAreaY) {
            // Touch is in button area - determine which button
            int columnX = BORDER_WIDTH + (column * columnWidth);
            int relativeX = x - columnX;
            int buttonWidth = (columnWidth - 15) / 2;

            // Check if assigned before returning button regions
            if (g_trainConfigs[column].assigned) {
                if (relativeX >= 5 && relativeX <= 5 + buttonWidth) {
                    // Config button
                    return (TouchRegion)(REGION_TRAIN1_CONFIG + (column * 2));
                } else if (relativeX >= 10 + buttonWidth && relativeX <= 10 + buttonWidth * 2) {
                    // Unassign button
                    return (TouchRegion)(REGION_TRAIN1_UNASSIGN + (column * 2));
                }
            }
        }

        // Not in button area or not assigned - return train column
        return (TouchRegion)column;
    }

    return REGION_NONE;
}

bool TouchHandler::showUnassignConfirmation() {
    LGFX* tft = Display::getTFT();

    // Modal dimensions
    int modalWidth = 300;
    int modalHeight = 150;
    int modalX = (tft->width() - modalWidth) / 2;
    int modalY = (tft->height() - modalHeight) / 2;

    // Draw semi-transparent overlay
    tft->fillRect(0, 0, tft->width(), tft->height(), 0x2104);

    // Draw modal box
    tft->fillRoundRect(modalX, modalY, modalWidth, modalHeight, 8, TFT_DARKGREY);
    tft->drawRoundRect(modalX, modalY, modalWidth, modalHeight, 8, TFT_WHITE);

    // Draw message
    tft->setTextColor(TFT_WHITE);
    tft->setTextSize(2);
    tft->setCursor(modalX + 30, modalY + 30);
    tft->println("Are you sure?");

    // Draw Y/N buttons
    int buttonWidth = 80;
    int buttonHeight = 40;
    int buttonY = modalY + modalHeight - buttonHeight - 20;
    int buttonGap = 20;
    int yButtonX = modalX + (modalWidth / 2) - buttonWidth - (buttonGap / 2);
    int nButtonX = modalX + (modalWidth / 2) + (buttonGap / 2);

    // Y button (green)
    tft->fillRoundRect(yButtonX, buttonY, buttonWidth, buttonHeight, 6, TFT_DARKGREEN);
    tft->setTextColor(TFT_WHITE);
    tft->setTextSize(3);
    tft->setCursor(yButtonX + 30, buttonY + 10);
    tft->print("Y");

    // N button (red)
    tft->fillRoundRect(nButtonX, buttonY, buttonWidth, buttonHeight, 6, TFT_MAROON);
    tft->setTextColor(TFT_WHITE);
    tft->setCursor(nButtonX + 30, buttonY + 10);
    tft->print("N");

    // Wait for touch input
    bool waiting = true;
    bool result = false;

    while (waiting) {
        FT6336U::TouchPoint tp = touch.read();

        if (tp.count > 0) {
            // Check if touch is on Y button
            if (tp.x >= yButtonX && tp.x <= yButtonX + buttonWidth &&
                tp.y >= buttonY && tp.y <= buttonY + buttonHeight) {
                result = true;
                waiting = false;
            }
            // Check if touch is on N button
            else if (tp.x >= nButtonX && tp.x <= nButtonX + buttonWidth &&
                     tp.y >= buttonY && tp.y <= buttonY + buttonHeight) {
                result = false;
                waiting = false;
            }

            // Debounce - wait for touch release
            delay(200);
            while (touch.read().count > 0) {
                delay(10);
            }
        }

        delay(10);
    }

    return result;
}

void TouchHandler::handleRegionTouch(TouchRegion region) {
    Serial.printf("Touch detected in region: %d\n", region);

    switch (region) {
        case REGION_TRAIN1:
        case REGION_TRAIN2:
        case REGION_TRAIN3:
            {
                int slotIndex = (int)region;
                if (!g_trainConfigs[slotIndex].assigned) {
                    // Show message that BLE is not implemented yet
                    Display::showMessage("BLE Scan - Phase 2", TFT_YELLOW);
                    delay(1500);
                    Display::showMainUI();  // Redraw UI
                }
            }
            break;

        case REGION_TRAIN1_CONFIG:
        case REGION_TRAIN2_CONFIG:
        case REGION_TRAIN3_CONFIG:
            {
                int slotIndex = (region - REGION_TRAIN1_CONFIG) / 2;
                Serial.printf("Config button for train %d\n", slotIndex);
                Display::showMessage("Config - Phase 2", TFT_CYAN);
                delay(1500);
                Display::showMainUI();
            }
            break;

        case REGION_TRAIN1_UNASSIGN:
        case REGION_TRAIN2_UNASSIGN:
        case REGION_TRAIN3_UNASSIGN:
            {
                int slotIndex = (region - REGION_TRAIN1_UNASSIGN) / 2;
                Serial.printf("Unassign requested for train %d\n", slotIndex);

                // Show confirmation modal and wait for response
                if (showUnassignConfirmation()) {
                    Serial.printf("Confirmed - Unassigning train %d\n", slotIndex);

                    // Unassign the train
                    g_trainConfigs[slotIndex].assigned = false;
                    g_trainConfigs[slotIndex].address = "";
                    g_trainConfigs[slotIndex].name = "Not Assigned";
                    g_trainStates[slotIndex].connected = false;

                    // Save config (will maintain slot positions)
                    Config::saveConfig();

                    // Redraw UI
                    Display::showMainUI();
                } else {
                    Serial.println("Unassign cancelled");
                    // Just redraw to remove the modal
                    Display::showMainUI();
                }
            }
            break;

        case REGION_HEADER:
            Serial.println("Header touched");
            break;

        default:
            break;
    }
}
