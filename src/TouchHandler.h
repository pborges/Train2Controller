#ifndef TOUCHHANDLER_H
#define TOUCHHANDLER_H

#include <Arduino.h>
#include "FT6336U.h"
#include "TrainData.h"

#define TOUCH_SDA 6
#define TOUCH_SCL 7
#define TOUCH_RST 16
#define TOUCH_INT 17

enum TouchRegion {
    REGION_NONE = -1,
    REGION_TRAIN1 = 0,
    REGION_TRAIN2 = 1,
    REGION_TRAIN3 = 2,
    REGION_HEADER = 3,
    REGION_TRAIN1_CONNECT = 10,
    REGION_TRAIN1_CONFIG = 11,
    REGION_TRAIN1_UNASSIGN = 12,
    REGION_TRAIN2_CONNECT = 13,
    REGION_TRAIN2_CONFIG = 14,
    REGION_TRAIN2_UNASSIGN = 15,
    REGION_TRAIN3_CONNECT = 16,
    REGION_TRAIN3_CONFIG = 17,
    REGION_TRAIN3_UNASSIGN = 18
};

class TouchHandler {
public:
    static bool begin();
    static void update();
    static TouchRegion getTouchedRegion();

private:
    static FT6336U touch;
    static unsigned long lastTouchTime;
    static TouchRegion currentRegion;
    static bool wasTouched;

    static TouchRegion mapCoordinateToRegion(uint16_t x, uint16_t y);
    static void handleRegionTouch(TouchRegion region);
    static bool showUnassignConfirmation();
    static int showTrainSelectionUI(int resultCount);
};

#endif // TOUCHHANDLER_H
