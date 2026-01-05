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
    REGION_HEADER = 3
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
};

#endif // TOUCHHANDLER_H
