#include "TouchHandler.h"
#include "Display.h"

#define BORDER_WIDTH 5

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
    // Header: y < 80
    // Train sections: y >= 80, divided into 3 columns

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
        return (TouchRegion)column;
    }

    return REGION_NONE;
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

        case REGION_HEADER:
            Serial.println("Header touched");
            break;

        default:
            break;
    }
}
