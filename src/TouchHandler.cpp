#include "TouchHandler.h"
#include "Display.h"
#include "Config.h"
#include "BLEManager.h"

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
        // Check if touch is in button area (bottom 55px: single row of buttons)
        int trainSectionHeight = 320 - TRAIN_SECTION_Y - BORDER_WIDTH;
        int bottomButtonHeight = 50;
        int bottomButtonY = TRAIN_SECTION_Y + trainSectionHeight - bottomButtonHeight - 5;

        if (y >= bottomButtonY && y < bottomButtonY + bottomButtonHeight) {
            // Touch is in button area - determine which button
            int columnX = BORDER_WIDTH + (column * columnWidth);
            int relativeX = x - columnX;
            int connectButtonWidth = ((columnWidth - 15) * 2) / 3;  // 2/3 of available width
            int unassignButtonWidth = (columnWidth - 15) - connectButtonWidth;  // Remaining 1/3

            // Check if assigned before returning button regions
            if (g_trainConfigs[column].assigned) {
                // Connect/Disconnect button (left 2/3)
                if (relativeX >= 5 && relativeX <= 5 + connectButtonWidth) {
                    return (TouchRegion)(REGION_TRAIN1_CONNECT + (column * 3));
                }
                // Unassign button (right 1/3)
                else if (relativeX >= 10 + connectButtonWidth && relativeX <= 10 + connectButtonWidth + unassignButtonWidth) {
                    return (TouchRegion)(REGION_TRAIN1_UNASSIGN + (column * 3));
                }
            }
        }

        // Check if touch is in button control area (between direction and bottom buttons)
        if (g_trainConfigs[column].assigned) {
            // Calculate button positions
            int nameBarHeight = 16;
            int lineHeight = 25;
            int buttonMargin = 10;
            int buttonAreaStartY = TRAIN_SECTION_Y + nameBarHeight + 5 + 30 + lineHeight + 5;  // After speed and direction

            int controlWidth = columnWidth - (buttonMargin * 2);
            int segmentWidth = controlWidth / 4;  // Each segment gets 1/4 of width
            int segmentHeight = segmentWidth;  // Square segments

            // Button 1 control area
            int button1ControlY = buttonAreaStartY + 12;  // Label + offset to control line
            int button2ControlY = buttonAreaStartY + 12 + segmentHeight + 5 + 12;  // After button 1

            int columnX = BORDER_WIDTH + (column * columnWidth);
            int relativeX = x - columnX;

            // Check if in button control rows
            if (y >= button1ControlY && y < button1ControlY + segmentHeight) {
                // Button 1 controls - four equal segments
                int segment1X = buttonMargin;
                int segment2X = segment1X + segmentWidth;
                int segment3X = segment2X + segmentWidth;
                int segment4X = segment3X + segmentWidth;

                if (relativeX >= segment1X && relativeX < segment2X) {
                    // Type segment
                    return (TouchRegion)(REGION_TRAIN1_BTN1_TYPE + (column * 6));
                } else if (relativeX >= segment2X && relativeX < segment3X) {
                    // Left arrow segment
                    return (TouchRegion)(REGION_TRAIN1_BTN1_DEC + (column * 6));
                } else if (relativeX >= segment3X && relativeX < segment4X) {
                    // Number display segment (treat as no-op, but could allow direct number entry)
                    return REGION_NONE;
                } else if (relativeX >= segment4X && relativeX < segment4X + segmentWidth) {
                    // Right arrow segment
                    return (TouchRegion)(REGION_TRAIN1_BTN1_INC + (column * 6));
                }
            } else if (y >= button2ControlY && y < button2ControlY + segmentHeight) {
                // Button 2 controls - four equal segments
                int segment1X = buttonMargin;
                int segment2X = segment1X + segmentWidth;
                int segment3X = segment2X + segmentWidth;
                int segment4X = segment3X + segmentWidth;

                if (relativeX >= segment1X && relativeX < segment2X) {
                    // Type segment
                    return (TouchRegion)(REGION_TRAIN1_BTN2_TYPE + (column * 6));
                } else if (relativeX >= segment2X && relativeX < segment3X) {
                    // Left arrow segment
                    return (TouchRegion)(REGION_TRAIN1_BTN2_DEC + (column * 6));
                } else if (relativeX >= segment3X && relativeX < segment4X) {
                    // Number display segment (treat as no-op, but could allow direct number entry)
                    return REGION_NONE;
                } else if (relativeX >= segment4X && relativeX < segment4X + segmentWidth) {
                    // Right arrow segment
                    return (TouchRegion)(REGION_TRAIN1_BTN2_INC + (column * 6));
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
                    // Start BLE scan and show selection UI
                    Serial.printf("Starting BLE scan for slot %d...\n", slotIndex);
                    Display::showMessage("Scanning for trains...", TFT_YELLOW);

                    // Perform BLE scan
                    if (BLEManager::startScan()) {
                        int resultCount = BLEManager::getScanResultCount();

                        if (resultCount == 0) {
                            Display::showMessage("No trains found", TFT_RED);
                            delay(2000);
                            Display::showMainUI();
                        } else {
                            // Show selection UI and get user choice
                            int selectedIndex = showTrainSelectionUI(resultCount);

                            if (selectedIndex >= 0) {
                                // User selected a train
                                ScanResult result = BLEManager::getScanResult(selectedIndex);
                                Serial.printf("User selected: %s (%s)\n",
                                    result.name.c_str(), result.address.c_str());

                                // Connect to train
                                Display::showMessage("Connecting...", TFT_CYAN);
                                if (BLEManager::connectToTrain(slotIndex, result.address)) {
                                    // Connection successful - update config
                                    g_trainConfigs[slotIndex].assigned = true;
                                    g_trainConfigs[slotIndex].address = result.address;
                                    g_trainConfigs[slotIndex].name = result.name;

                                    // Set default sounds and functions
                                    g_trainConfigs[slotIndex].sounds[0] = "Horn";
                                    g_trainConfigs[slotIndex].sounds[1] = "Whistle";
                                    g_trainConfigs[slotIndex].soundCount = 2;
                                    g_trainConfigs[slotIndex].functionCount = 0;

                                    // Set default button commands
                                    g_trainConfigs[slotIndex].button1Command = "S1";
                                    g_trainConfigs[slotIndex].button2Command = "S2";

                                    // Save config
                                    Config::saveConfig();

                                    // Clear the "Connecting..." message first
                                    Display::showMainUI();
                                    Display::showMessage("Connected!", TFT_GREEN);
                                    delay(1000);
                                } else {
                                    // Clear the "Connecting..." message first
                                    Display::showMainUI();
                                    Display::showMessage("Connection failed", TFT_RED);
                                    delay(2000);
                                }
                            }

                            Display::showMainUI();
                        }
                    } else {
                        Display::showMessage("Scan failed", TFT_RED);
                        delay(2000);
                        Display::showMainUI();
                    }
                }
            }
            break;

        case REGION_TRAIN1_CONNECT:
        case REGION_TRAIN2_CONNECT:
        case REGION_TRAIN3_CONNECT:
            {
                int slotIndex = (region - REGION_TRAIN1_CONNECT) / 3;
                Serial.printf("Connect/Disconnect button for train %d\n", slotIndex);

                if (g_trainStates[slotIndex].connected) {
                    // Disconnect
                    Serial.printf("Disconnecting train %d\n", slotIndex);
                    BLEManager::disconnectTrain(slotIndex);
                    Display::showMainUI();
                } else {
                    // Connect
                    Serial.printf("Connecting to train %d at %s\n", slotIndex, g_trainConfigs[slotIndex].address.c_str());
                    Display::showMessage("Connecting...", TFT_CYAN);

                    if (BLEManager::connectToTrain(slotIndex, g_trainConfigs[slotIndex].address)) {
                        // Clear the "Connecting..." message first
                        Display::showMainUI();
                        Display::showMessage("Connected!", TFT_GREEN);
                        delay(1000);
                    } else {
                        // Clear the "Connecting..." message first
                        Display::showMainUI();
                        Display::showMessage("Connection failed", TFT_RED);
                        delay(2000);
                    }
                    Display::showMainUI();
                }
            }
            break;

        case REGION_TRAIN1_CONFIG:
        case REGION_TRAIN2_CONFIG:
        case REGION_TRAIN3_CONFIG:
            {
                int slotIndex = (region - REGION_TRAIN1_CONFIG) / 3;
                Serial.printf("Config button for train %d\n", slotIndex);
                Display::showMessage("Config - TBD", TFT_CYAN);
                delay(1500);
                Display::showMainUI();
            }
            break;

        case REGION_TRAIN1_UNASSIGN:
        case REGION_TRAIN2_UNASSIGN:
        case REGION_TRAIN3_UNASSIGN:
            {
                int slotIndex = (region - REGION_TRAIN1_UNASSIGN) / 3;
                Serial.printf("Unassign requested for train %d\n", slotIndex);

                // Show confirmation modal and wait for response
                if (showUnassignConfirmation()) {
                    Serial.printf("Confirmed - Unassigning train %d\n", slotIndex);

                    // Disconnect from BLE
                    BLEManager::disconnectTrain(slotIndex);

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

        // Button 1 Type (S/F) toggle handlers
        case REGION_TRAIN1_BTN1_TYPE:
        case REGION_TRAIN2_BTN1_TYPE:
        case REGION_TRAIN3_BTN1_TYPE:
            {
                int slotIndex = (region - REGION_TRAIN1_BTN1_TYPE) / 6;
                handleButtonTypeToggle(slotIndex, 1);
            }
            break;

        // Button 2 Type (S/F) toggle handlers
        case REGION_TRAIN1_BTN2_TYPE:
        case REGION_TRAIN2_BTN2_TYPE:
        case REGION_TRAIN3_BTN2_TYPE:
            {
                int slotIndex = (region - REGION_TRAIN1_BTN2_TYPE) / 6;
                handleButtonTypeToggle(slotIndex, 2);
            }
            break;

        // Button 1 Decrement handlers
        case REGION_TRAIN1_BTN1_DEC:
        case REGION_TRAIN2_BTN1_DEC:
        case REGION_TRAIN3_BTN1_DEC:
            {
                int slotIndex = (region - REGION_TRAIN1_BTN1_DEC) / 6;
                handleButtonNumberChange(slotIndex, 1, -1);
            }
            break;

        // Button 1 Increment handlers
        case REGION_TRAIN1_BTN1_INC:
        case REGION_TRAIN2_BTN1_INC:
        case REGION_TRAIN3_BTN1_INC:
            {
                int slotIndex = (region - REGION_TRAIN1_BTN1_INC) / 6;
                handleButtonNumberChange(slotIndex, 1, 1);
            }
            break;

        // Button 2 Decrement handlers
        case REGION_TRAIN1_BTN2_DEC:
        case REGION_TRAIN2_BTN2_DEC:
        case REGION_TRAIN3_BTN2_DEC:
            {
                int slotIndex = (region - REGION_TRAIN1_BTN2_DEC) / 6;
                handleButtonNumberChange(slotIndex, 2, -1);
            }
            break;

        // Button 2 Increment handlers
        case REGION_TRAIN1_BTN2_INC:
        case REGION_TRAIN2_BTN2_INC:
        case REGION_TRAIN3_BTN2_INC:
            {
                int slotIndex = (region - REGION_TRAIN1_BTN2_INC) / 6;
                handleButtonNumberChange(slotIndex, 2, 1);
            }
            break;

        default:
            break;
    }
}

void TouchHandler::handleButtonTypeToggle(int slotIndex, int buttonNum) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;
    if (!g_trainConfigs[slotIndex].assigned) return;

    String& command = (buttonNum == 1) ? g_trainConfigs[slotIndex].button1Command : g_trainConfigs[slotIndex].button2Command;

    // Parse current command
    if (command.length() < 2) return;
    char currentType = command[0];
    char number = command[1];

    // Toggle between S and F
    char newType = (currentType == 'S') ? 'F' : 'S';
    command = String(newType) + String(number);

    Serial.printf("Button %d type toggled to %c for train %d (new command: %s)\n", buttonNum, newType, slotIndex, command.c_str());

    // Save config
    Config::saveConfig();

    // Update display
    Display::updateTrainButtons(slotIndex);
}

void TouchHandler::handleButtonNumberChange(int slotIndex, int buttonNum, int delta) {
    if (slotIndex < 0 || slotIndex >= MAX_TRAINS) return;
    if (!g_trainConfigs[slotIndex].assigned) return;

    String& command = (buttonNum == 1) ? g_trainConfigs[slotIndex].button1Command : g_trainConfigs[slotIndex].button2Command;

    // Parse current command
    if (command.length() < 2) return;
    char type = command[0];
    int currentNumber = command[1] - '0';  // Convert ASCII to int

    // Increment/decrement with wrapping (1-9)
    int newNumber = currentNumber + delta;
    if (newNumber < 1) newNumber = 9;
    if (newNumber > 9) newNumber = 1;

    command = String(type) + String(newNumber);

    Serial.printf("Button %d number changed to %d for train %d (new command: %s)\n", buttonNum, newNumber, slotIndex, command.c_str());

    // Save config
    Config::saveConfig();

    // Update display
    Display::updateTrainButtons(slotIndex);
}

int TouchHandler::showTrainSelectionUI(int resultCount) {
    LGFX* tft = Display::getTFT();

    // Clear screen and show train list
    tft->fillScreen(TFT_BLACK);

    // Draw title
    tft->setTextColor(TFT_WHITE);
    tft->setTextSize(2);
    tft->setCursor(10, 10);
    tft->println("Select Train:");

    // Draw cancel button
    int cancelButtonY = tft->height() - 50;
    tft->fillRoundRect(10, cancelButtonY, 100, 40, 6, TFT_MAROON);
    tft->setTextColor(TFT_WHITE);
    tft->setTextSize(2);
    tft->setCursor(20, cancelButtonY + 12);
    tft->print("Cancel");

    // Draw train list (max 5 visible)
    int listY = 50;
    int itemHeight = 50;
    int maxVisible = 5;
    int visibleCount = (resultCount > maxVisible) ? maxVisible : resultCount;

    for (int i = 0; i < visibleCount; i++) {
        ScanResult result = BLEManager::getScanResult(i);
        int y = listY + (i * itemHeight);

        // Draw item background
        tft->fillRoundRect(10, y, tft->width() - 20, itemHeight - 5, 6, TFT_DARKGREY);

        // Draw train name
        tft->setTextColor(TFT_WHITE);
        tft->setTextSize(2);
        tft->setCursor(20, y + 5);
        tft->println(result.name);

        // Draw MAC address
        tft->setTextColor(TFT_LIGHTGREY);
        tft->setTextSize(1);
        tft->setCursor(20, y + 28);
        tft->printf("%s (RSSI: %d)", result.address.c_str(), result.rssi);
    }

    // Wait for touch input
    bool waiting = true;
    int selectedIndex = -1;

    while (waiting) {
        FT6336U::TouchPoint tp = touch.read();

        if (tp.count > 0) {
            // Check if touch is on cancel button
            if (tp.x >= 10 && tp.x <= 110 &&
                tp.y >= cancelButtonY && tp.y <= cancelButtonY + 40) {
                selectedIndex = -1;
                waiting = false;
            }
            // Check if touch is on a train item
            else if (tp.x >= 10 && tp.x <= tft->width() - 10) {
                for (int i = 0; i < visibleCount; i++) {
                    int y = listY + (i * itemHeight);
                    if (tp.y >= y && tp.y <= y + itemHeight - 5) {
                        selectedIndex = i;
                        waiting = false;
                        break;
                    }
                }
            }

            // Debounce - wait for touch release
            delay(200);
            while (touch.read().count > 0) {
                delay(10);
            }
        }

        delay(10);
    }

    return selectedIndex;
}
