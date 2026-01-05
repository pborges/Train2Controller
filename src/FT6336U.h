#ifndef FT6336U_H
#define FT6336U_H

#include <Arduino.h>
#include <Wire.h>

// FT6336U Touch Controller Class
class FT6336U {
public:
    struct TouchPoint {
        uint16_t x;
        uint16_t y;
        uint8_t count;
    };

    FT6336U(const uint8_t sda, const uint8_t scl, const uint8_t rst, const uint8_t interrupt, const bool landscape = false)
        : _sda(sda), _scl(scl), _rst(rst), _int(interrupt), _addr(0x38), _landscape(landscape) {}

    bool begin(const uint32_t frequency = 400000) {
        Serial.println("Initializing FT6336U touch controller...");

        // Reset touch controller
        pinMode(_rst, OUTPUT);
        digitalWrite(_rst, HIGH);
        delay(10);
        digitalWrite(_rst, LOW);
        delay(10);
        digitalWrite(_rst, HIGH);
        delay(100);

        // Configure interrupt pin
        pinMode(_int, INPUT_PULLUP);

        // Initialize I2C
        Wire.begin(_sda, _scl, frequency);
        delay(50);

        // Try to read chip ID to verify communication
        if (!_readRegister(0xA3, _chipID)) {
            Serial.println("ERROR: Failed to read FT6336U chip ID");
            return false;
        }

        Serial.printf("FT6336U initialized (Chip ID: 0x%02X)\n", _chipID);
        return true;
    }

    TouchPoint read() const {
        TouchPoint point = {0, 0, 0};

        // Always read touch data (don't rely only on interrupt)
        Wire.beginTransmission(_addr);
        Wire.write(0x00);  // Start from register 0
        if (Wire.endTransmission(false) == 0) {
            Wire.requestFrom((uint8_t)_addr, (uint8_t)16);

            if (Wire.available() >= 7) {
                uint8_t data[16];
                for (int i = 0; i < 16 && Wire.available(); i++) {
                    data[i] = Wire.read();
                }

                // FT6336U register map:
                // 0x02: Number of touch points
                // 0x03-0x06: First touch coordinates
                point.count = data[2] & 0x0F;

                if (point.count > 0) {
                    uint16_t rawX = ((data[3] & 0x0F) << 8) | data[4];
                    uint16_t rawY = ((data[5] & 0x0F) << 8) | data[6];

                    // Transform coordinates based on orientation
                    if (_landscape) {
                        // Portrait to landscape transformation (rotation 1: 90 degrees clockwise)
                        // Portrait: 320w x 480h -> Landscape: 480w x 320h
                        point.x = rawY;           // landscape_x = portrait_y
                        point.y = 320 - rawX;     // landscape_y = portrait_height - portrait_x
                    } else {
                        // Portrait mode - use raw coordinates
                        point.x = rawX;
                        point.y = rawY;
                    }
                }
            }
        }

        return point;
    }

    bool isTouched() const {
        return digitalRead(_int) == LOW;
    }

    uint8_t getChipID() const {
        return _chipID;
    }

private:
    uint8_t _sda;
    uint8_t _scl;
    uint8_t _rst;
    uint8_t _int;
    uint8_t _addr;
    uint8_t _chipID{};
    bool _landscape;

    bool _readRegister(uint8_t reg, uint8_t &value) const {
        Wire.beginTransmission(_addr);
        Wire.write(reg);
        if (Wire.endTransmission(false) != 0) {
            return false;
        }

        Wire.requestFrom((uint8_t)_addr, static_cast<uint8_t>(1));
        if (Wire.available()) {
            value = Wire.read();
            return true;
        }
        return false;
    }
};

#endif // FT6336U_H
