# Train2Controller2

## Overview

The Train2Controller is a dedicated hardware interface built around the ESP32-S3 microcontroller. It provides
simultaneous control of up to three Train2 locomotives over Bluetooth Low Energy (BLE), offering tactile control through
physical sliders, switches, and buttons, combined with a graphical touch-screen interface for status monitoring and
configuration.

## Hardware Components

### Per-Locomotive Controls (×3)

Each of the three locomotive control channels includes the following components:

- **10kΩ Slider Potentiometer** - Analog speed control mapped to protocol speed values (175-255)
- **Direction Toggle Switch** - Binary direction control (Forward/Reverse)
- **Momentary Push Button 1** - User-programmable function (default: horn/sound effect trigger)
- **Momentary Push Button 2** - User-programmable function (default: auxiliary control)

### Shared Controller Components

- **Emergency Stop (E-STOP) Button** - Immediately transmits stop commands to all connected locomotives
- **ST7796S SPI Display Module** - 4.0-inch 320×480 TFT LCD with capacitive touch interface for status display and
  configuration
- **SD Card Slot** - Storage for configuration files and user settings

## Features

- **Bluetooth Low Energy Train Discovery** - Automatically scans for and enumerates compatible Train2 locomotives within
  range
- **Real-Time Physical Control** - Dedicated hardware controls for speed, direction, and programmable sound effects per
  locomotive
- **Multi-Train Operation** - Simultaneous independent control of up to three locomotives
- **Visual Status Monitoring** - Touch-screen display showing real-time locomotive state including speed, direction, and
  active functions
- **Persistent Configuration** - SD card storage for locomotive assignments, button mappings, and user preferences
- **Emergency Stop Function** - Hardware E-STOP button immediately halts all connected locomotives

## User Interface

### Display Layout (Landscape mode)

The 320×480 pixel display is divided into two primary horizontal sections:

#### Controller Status Section (Upper 1/3)

The top section displays controller-wide status and configuration options:

- **E-STOP Status Indicator** - Visual border around the entire display:
    - **Red border**: E-STOP is active, all trains stopped
    - **Green border**: Normal operation

#### Train Status Section (Lower 2/3)

The bottom section is divided into three equal vertical columns, one per locomotive control slot. Each column displays:

- **Locomotive Identifier** - User-defined name from configuration file (defaults to Bluetooth device ID)
    - **BLE Connection Status** - Colored background bar behind name:
        - **Dark green**: BLE connected
        - **Dark red/maroon**: Disconnected or not yet connected
- **Current Speed** - Numeric speed value (000-255)
- **Direction Indicator** - Forward (FWD) or Reverse (REV)
- **Button 1 Label and Status** - Configurable label (default: "Horn")
- **Button 2 Label and Status** - Configurable label (default: "Aux")

Unassigned slots display "Not Assigned" placeholder text.
When Not assigned, pressing the slot will scan for a nearby locomotive and assign it to the slot.

Visual separators (white lines) delineate each train column for clarity.

### Boot Sequence

On power-up, the controller displays a welcome message:

```
Train2 Controller v2.0
```

The system then initializes BLE, loads configuration from SD card, and attempts to reconnect to previously assigned
locomotives.

## Discovery Protocol

### BLE Device Scanning

The controller uses active BLE scanning to discover nearby Train2 locomotives. When the user initiates a scan (by
tapping an unassigned train slot or the "Assign" button), the controller performs a 3-second scan for compatible
devices.

**Device Filtering:**

Train2 locomotives are identified using a **name-based filter** rather than service advertisements. The controller
accepts devices that meet either of these criteria:

1. **Device name contains "TRAIN-"** (case-sensitive) - Primary filter method
2. **Device advertises Nordic UART Service** (UUID: `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`) - Secondary filter

**Why Name-Based Filtering?**

Many BLE devices, including Train2 locomotives, do not advertise their full service list in advertisement packets to
conserve battery and reduce packet size. The Nordic UART Service is typically only visible after connecting to the
device. By filtering on the device name pattern `TRAIN-*`, the controller can identify compatible locomotives during the
initial scan without requiring a connection attempt.

**Example Device Names:**

- `TRAIN-3E71D4` - Locomotive with MAC suffix
- `TRAIN-EXPRESS` - Custom-named locomotive
- `TRAIN-001` - Numbered locomotive

Devices discovered during scanning are presented in a list showing the device name and MAC address for user selection.

### BLE Connection and Communication

The controller communicates with Train2 locomotives using newline-delimited ASCII command strings transmitted via
Bluetooth Low Energy. Each command packet specifies the desired locomotive state including motor direction, speed, and
sound effect selection.

#### Service and Characteristic UUIDs

The controller implements the Nordic UART Service (NUS) profile for serial-like communication over BLE:

```c
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"  // NUS Service
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"  // RX Characteristic (Controller → Train)
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"  // TX Characteristic (Train → Controller)
```

#### Watchdog Timer (Dead Man's Switch)

For safety, locomotives implement a communication watchdog timer. If no valid command packet is received within 1
second, the locomotive automatically executes a safety stop command (`F000_`), halting the motor and silencing all audio
outputs. This feature is active only for BLE connections and does not apply to serial UART communications.

### Configuration Parameters

The following preprocessor definitions allow adjustment of operational parameters without code modification:

```c
#define SPEED_MIN 175    // Minimum speed value (potentiometer lower limit)
#define SPEED_MAX 255    // Maximum speed value (potentiometer upper limit)
#define VERSION "2.0"    // Controller firmware version string
```

**Note:** Potentiometer readings are linearly mapped to the `SPEED_MIN` to `SPEED_MAX` range. Adjust these values to
change speed response characteristics.

### Command Packet Format

Each command packet consists of 5 ASCII characters followed by a newline delimiter (`\n`):

| Position | Character Count | Field        | Description                                      |
|----------|-----------------|--------------|--------------------------------------------------|
| 1        | 1               | Direction    | Motor direction: `F` (Forward) or `R` (Reverse)  |
| 2-4      | 3               | Speed        | Motor speed as 3-digit ASCII decimal (000-255)   |
| 5        | 1               | Sound Effect | Active sound effect identifier (see table below) |
| 6        | 1               | Terminator   | Newline character (`\n`)                         |

#### Example Packets

- `F175H\n` - Forward at speed 175 with horn active
- `R200_\n` - Reverse at speed 200 with no sound
- `F000_\n` - Forward direction, stopped (speed 000), no sound

**Note:** This controller implementation transmits speed values in the range 175-255 during normal operation, or 000
when stopped (via E-STOP or zero potentiometer position).

### Sound Effect Codes

The sound effect character is sent in position 5 of the command packet. Standard codes include:

| Code | Effect  | Description               |
|------|---------|---------------------------|
| `_`  | Silent  | No sound effect active    |
| `H`  | Horn    | Horn/whistle sound effect |
| `B`  | Bell    | Bell sound effect         |
| `W`  | Whistle | Whistle sound effect      |

**Custom Sound Effects:**

Additional sound effect codes can be defined in your locomotive firmware and mapped to controller buttons via the YAML
configuration file. Each button can be configured with any single-character command code that your locomotive supports.

**Example:**

```yaml
button1:
  label: "Air Horn"
  command: "A"  # Custom code 'A' for air horn
button2:
  label: "Crossing"
  command: "X"  # Custom code 'X' for crossing signal
```

The command character is transmitted directly in the protocol packet, allowing full customization of button
functionality
without firmware changes to the controller.

## Configuration File

The controller uses an SD card to store persistent train assignments and button configurations.

### File Location

Place a file named `config.yml` in the root directory of your SD card.

### File Format

The configuration file uses YAML format for better readability and structure:

```yaml
trains:
  # Train Slot 1
  - address: "AA:BB:CC:DD:EE:FF"
    name: "Express Locomotive"
    button1:
      label: "Horn"
      command: "H"
    button2:
      label: "Bell"
      command: "B"

  # Train Slot 2
  - address: "11:22:33:44:55:66"
    name: "Freight Engine"
    button1:
      label: "Whistle"
      command: "W"
    button2:
      label: "Brake"
      command: "X"

  # Train Slot 3
  - address: "99:88:77:66:55:44"
    name: "Passenger Train"
    button1:
      label: "Horn"
      command: "H"
    button2:
      label: "Aux"
      command: "A"
```

### Field Descriptions

- **address** - Bluetooth MAC address of the train (discovered via BLE scan)
- **name** - Custom name displayed on screen (max ~15 characters recommended)
- **button1/button2** - Button configuration with two sub-fields:
    - **label** - Display name shown on screen (e.g., "Horn", "Bell")
    - **command** - Single character sent in protocol packet (e.g., "H", "B")

### YAML Format Notes

- Indent train entries with **two spaces** under `trains:`
- Each train starts with `- ` (dash and space)
- Field values should be quoted (e.g., `"Express Locomotive"`)
- Lines starting with `#` are comments and ignored
- Empty lines are ignored
- Maximum 3 train configurations
- When trains are assigned via the touch UI, the file is automatically updated in YAML format
- Controller attempts to auto-reconnect to configured trains on boot

### Creating the Config File

**Option 1: Manual Creation**

1. Copy `config.yml.example` from the project to your SD card
2. Rename it to `config.yml`
3. Edit with actual train BLE addresses (discovered via controller's BLE scan)

**Option 2: Automatic Creation**

1. Insert blank SD card
2. Boot controller
3. Use touch UI to assign trains (tap "Assign" button)
4. Config file (`config.yml`) is created/updated automatically

# Hardware Modules

- ESP32-S3 with Bluetooth Low Energy
- ST7796S 4.0" 320×480 TFT LCD with FT6336U capacitive touch controller and SD card interface for loading config files
- 10k potentiometers for speed control
- Toggle switch for direction control
- Toggle for e-stop
- Push buttons for Aux functions

### ST7796S Display Module Pin Configuration

This module is a 4.0-inch 320×480 TFT LCD with ST7796S controller, FT6336U capacitive touch controller (I2C address
0x38), and integrated SD card reader.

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

### Physical Control Pin Assignments

All control inputs are located on the RIGHT side of the ESP32-S3 for convenient wiring.

#### Speed Control (Analog Inputs - 10kΩ Potentiometers)

**IMPORTANT**: All speed pots MUST use ADC1 channels. ADC2 does not work when BLE/WiFi is active on ESP32-S3.
**Potentiometers MUST be connected to 3.3V** (NOT 5V). The ESP32-S3 ADC maximum input is 3.3V.

| Control       | GPIO | ADC Channel | Side  | Notes                                   |
|---------------|------|-------------|-------|-----------------------------------------|
| Train 1 Speed | 1    | ADC1_CH0    | RIGHT | 0-3.3V mapped to 175-255 speed          |
| Train 2 Speed | 2    | ADC1_CH1    | RIGHT | 0-3.3V mapped to 175-255 speed          |
| Train 3 Speed | 3    | ADC1_CH2    | RIGHT | 0-3.3V mapped to 175-255 speed (UPDATED)|

#### Direction Control (Digital Inputs - Toggle Switches with Internal Pull-ups)

| Control           | GPIO | Side  | Logic                     |
|-------------------|------|-------|---------------------------|
| Train 1 Direction | 42   | RIGHT | LOW=Reverse, HIGH=Forward |
| Train 2 Direction | 41   | RIGHT | LOW=Reverse, HIGH=Forward |
| Train 3 Direction | 40   | RIGHT | LOW=Reverse, HIGH=Forward |

#### Effect Buttons (Digital Inputs - Momentary Push Buttons with Internal Pull-ups)

| Control          | GPIO | Side  | Function               |
|------------------|------|-------|------------------------|
| Train 1 Button 1 | 39   | RIGHT | Programmable (Horn)    |
| Train 1 Button 2 | 38   | RIGHT | Programmable (Bell)    |
| Train 2 Button 1 | 45   | RIGHT | Programmable (Whistle) |
| Train 2 Button 2 | 19   | RIGHT | Programmable (Aux)     |
| Train 3 Button 1 | 0    | RIGHT | Programmable (Whistle) |
| Train 3 Button 2 | 21   | RIGHT | Programmable (Aux)     |

**Note:** GPIOs 35, 36, and 37 are used for PSRAM and cannot be used for buttons.

#### Emergency Stop (Digital Input - Toggle Switch with Internal Pull-down)

| Control | GPIO | Side  | Logic                                              |
|---------|------|-------|----------------------------------------------------|
| E-STOP  | 47   | RIGHT | HIGH=Normal operation, LOW/Floating=EMERGENCY STOP |

**E-STOP Fail-Safe Behavior**: The E-STOP pin uses an internal pull-down resistor. In normal operation, the E-STOP
switch connects the pin to 3.3V (HIGH = "all clear" signal). If the wire disconnects or the switch fails open, the pin
will be pulled LOW by the internal resistor, triggering an emergency stop on all locomotives. This ensures fail-safe
operation: any fault condition results in an emergency stop.

### ESP32-S3 Pin Layout

| CONNECTIONS    | ESP LEFT | ESP RIGHT | CONNECTIONS        |
|----------------|----------|-----------|--------------------|
|                | 3.3V     | TX        |                    |
|                | EN       | RX        |                    |
|                | 4        | 1         | Train1_Speed (ADC) |
|                | 5        | 2         | Train2_Speed (ADC) |
| CTP_SDA        | 6        | 42        | Train1_Direction   |
| CTP_SCL        | 7        | 41        | Train2_Direction   |
| LCD_RST        | 8        | 40        | Train3_Direction   |
| LCD_RS/DC      | 9        | 39        | Train1_Button1     |
| LCD_CS         | 10       | 38        | Train1_Button2     |
| SPI_MOSI       | 11       | 37        | PSRAM (reserved)   |
| SPI_SCK        | 12       | 36        | PSRAM (reserved)   |
| SPI_MISO       | 13       | 35        | PSRAM (reserved)   |
| SD_CS          | 14       | 0         | Train3_Button1     |
| LED_BL         | 15       | 45        | Train2_Button1     |
| CTP_RST        | 16       | 48        |                    |
| CTP_INT        | 17       | 47        | E-STOP (pull-down) |
|                | 18       | 21        | Train3_Button2     |
| Train3_Speed   | 3        | 20        |                    |
|                | 46       | 19        | Train2_Button2     |
| LCD_VCC        | 5V       | GND       | LCD_GND            |
