# Train2Controler2

# Hardware

- ESP32-S3 with Bluetooth Low Energy
- ST7796S 4.0" 320×480 TFT LCD with FT6336U capacitive touch controller and SD card interface for loading config files
- 10k potentiometers for speed control
- Toggle switch for direction control
- Toggle for e-stop
- Push buttons for Aux functions

### ST7796S Display Module Pin Configuration

This module is a 4.0-inch 320×480 TFT LCD with ST7796S controller, FT6336U capacitive touch controller (I2C address 0x38), and integrated SD card reader.

| Pin | Label     | Function            | Description                                                                         |
|-----|-----------|---------------------|-------------------------------------------------------------------------------------|
| 1   | VCC       | Power Supply        | Positive power supply (5V recommended; 3.3V supported but backlight will be dimmer) |
| 2   | GND       | Ground              | Power supply ground reference                                                       |
| 3   | LCD_CS    | LCD Chip Select     | SPI chip select for LCD controller (active-low)                                     |
| 4   | LCD_RST   | LCD Reset           | LCD hardware reset signal (active-low)                                              |
| 5   | LCD_RS    | LCD Register Select | Command/Data selection (LOW=command, HIGH=data) - Also called DC (Data/Command)     |
| 6   | SDI(MOSI) | SPI Data Out        | SPI Master Out Slave In data line (shared with SD card)                             |
| 7   | SCK       | SPI Clock           | SPI clock signal (shared with SD card)                                              |
| 8   | LED       | Backlight Control   | Backlight enable/PWM control (optional, can tie to VCC for always-on)               |
| 9   | SDO(MISO) | SPI Data In         | SPI Master In Slave Out data line (shared with SD card)                             |
| 10  | CTP_SCL   | Touch I2C Clock     | I2C clock signal for FT6336U touch controller                                       |
| 11  | CTP_RST   | Touch Reset         | FT6336U touch controller reset (active-low)                                         |
| 12  | CTP_SDA   | Touch I2C Data      | I2C data signal for FT6336U touch controller                                        |
| 13  | CTP_INT   | Touch Interrupt     | FT6336U touch event interrupt output (active-low when touch detected)               |
| 14  | SD_CS     | SD Card Chip Select | SPI chip select for SD card reader (active-low)                                     |

# Hardware Connections

## ESP32-S3 Pin Assignments

### ST7796S LCD Module (All pins on LEFT side)

| Function  | LCD Pin | ESP32-S3 GPIO | ESP Side | Description           |
|-----------|---------|---------------|----------|-----------------------|
| VCC       | 1       | 5V            | LEFT     | Power supply (5V)     |
| GND       | 2       | GND           | RIGHT    | Ground                |
| LCD_CS    | 3       | GPIO 10       | LEFT     | LCD Chip Select       |
| LCD_RST   | 4       | GPIO 8        | LEFT     | LCD Reset             |
| LCD_RS/DC | 5       | GPIO 9        | LEFT     | LCD Data/Command      |
| SDI(MOSI) | 6       | GPIO 11       | LEFT     | SPI MOSI (shared)     |
| SCK       | 7       | GPIO 12       | LEFT     | SPI Clock (shared)    |
| LED       | 8       | GPIO 15       | LEFT     | Backlight PWM control |
| SDO(MISO) | 9       | GPIO 13       | LEFT     | SPI MISO (shared)     |
| CTP_SCL   | 10      | GPIO 7        | LEFT     | FT6336U I2C Clock     |
| CTP_RST   | 11      | GPIO 16       | LEFT     | FT6336U Reset         |
| CTP_SDA   | 12      | GPIO 6        | LEFT     | FT6336U I2C Data      |
| CTP_INT   | 13      | GPIO 17       | LEFT     | FT6336U Interrupt     |
| SD_CS     | 14      | GPIO 14       | LEFT     | SD Card Chip Select   |

### ESP32-S3 Pin Layout

| CONNECTIONS | ESP LEFT | ESP RIGHT | CONNECTIONS |
|-------------|----------|-----------|-------------|
|             | 3.3V     | TX        |             |
|             | EN       | RX        |             |
|             | 4        | 1         |             |
|             | 5        | 2         |             |
| CTP_SDA     | 6        | 42        |             |
| CTP_SCL     | 7        | 41        |             |
| LCD_RST     | 8        | 40        |             |
| LCD_RS/DC   | 9        | 39        |             |
| LCD_CS      | 10       | 38        |             |
| SPI_MOSI    | 11       | 37        |             |
| SPI_SCK     | 12       | 36        |             |
| SPI_MISO    | 13       | 35        |             |
| SD_CS       | 14       | 0         |             |
| LED_BL      | 15       | 45        |             |
| CTP_RST     | 16       | 48        |             |
| CTP_INT     | 17       | 47        |             |
|             | 18       | 21        |             |
|             | 3        | 20        |             |
|             | 46       | 19        |             |
| LCD_VCC     | 5V       | GND       | LCD_GND     |
