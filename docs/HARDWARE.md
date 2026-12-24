# IKKACHI hardware

The parts for each build phase, the pin map and the phase 1 build steps.

## Pin map

| Part | ESP32 pin | Notes |
|---|---|---|
| OLED SDA | GPIO 21 | I2C data |
| OLED SCL | GPIO 22 | I2C clock |
| OLED VCC | 3V3 | |
| OLED GND | GND | I2C address `0x3C` |
| Button UP | GPIO 13 | Other leg to GND |
| Button DOWN | GPIO 12 | Other leg to GND |
| Button LEFT | GPIO 14 | Other leg to GND |
| Button RIGHT | GPIO 27 | Other leg to GND |
| Button OK | GPIO 26 | Other leg to GND |
| Button PANIC | GPIO 25 | Other leg to GND, kept apart from the navigation buttons |
| Buzzer + | GPIO 5 | Through a 220 ohm resistor |
| Buzzer - | GND | |

The buttons use the ESP32's internal pull-up resistors (`INPUT_PULLUP`), so they need no external resistors. A press reads as LOW.

### Buzzer type

The firmware is set up for an active buzzer, which makes one fixed tone:

```cpp
#define ACTIVE_BUZZER 1
```

Change the value to `0` for a passive buzzer. The firmware then uses `tone()` and plays different pitches.

## Phase 1: display, buttons, clock, Wi-Fi and PANIC

| Part | Qty | What to ask for | Alternative |
|---|---|---|---|
| ESP32 DevKit V1 | 1 | 30-pin ESP32 development board | |
| OLED display | 1 | 0.96 inch I2C OLED, SSD1306, 128 x 64, 4 pins | 1.3 inch OLED if it uses the SSD1306. An SH1106 needs a code change. |
| RTC module | 1 | DS3231 I2C module with a CR2032 holder | DS1307 works but drifts |
| Coin cell | 1 | CR2032, for the RTC | |
| Push buttons | 8 | 6 x 6 mm tactile switch, through-hole. 6 are needed, 2 are spares. | |
| Buzzer | 1 | Active or passive, 3.3 V to 5 V. See "Buzzer type" above. | |
| Resistor | 1 | 220 ohm, for the buzzer | |
| Breadboard | 1 | Full-size, 830 tie points | Two half-size boards |
| Jumper wires | 3 packs | Male-male, male-female and female-female | |
| USB cable | 1 | Micro-USB data cable, not a charge-only cable | |

The RTC module is not used by firmware v0.3 yet. It is on the list because the real-time clock is the next step for ChronoCore.

## Phase 2: battery, charging and USB-C power

| Part | Qty | What to ask for | Alternative |
|---|---|---|---|
| LiPo battery | 1 | 3.7 V, 1000 mAh, with a protection circuit | 500 mAh or 1800 mAh, also with protection |
| Charger board | 1 | TP4056 with protection, USB-C | Micro-USB version |
| Schottky diodes | 4 | 1N5819 | SS14 or SB140 |
| Boost converter | 1 | MT3608 step-up module, set to 5 V | XL6009 |
| Slide switch | 2 | SS12D00 SPDT | Any small slide or toggle switch |
| Resistors | 5 | 100 kilo-ohm x 2 and 10 kilo-ohm x 3, for the battery voltage divider | |
| Multimeter | 1 | Any digital multimeter, to set the boost converter to 5 V | |

## Phase 3: NFC and infrared remote

| Part | Qty | What to ask for | Alternative |
|---|---|---|---|
| NFC module | 1 | PN532 NFC module V3 | RC522 reads tag IDs only and needs different pins and code |
| NFC tags | 10 | NTAG215 cards or stickers | NTAG213 |
| IR LED | 2 | 940 nm, 5 mm | |
| IR receiver | 1 | TSOP38238 or VS1838B, 38 kHz | TSOP1738 or TSOP4838 |
| Transistor | 3 | 2N2222A (NPN) | BC547 or BC337 |
| 433 MHz modules | 1 pair | Transmitter and receiver, for GateKey | |

## Phase 4: finishing the build

| Part | Qty | What to ask for | Alternative |
|---|---|---|---|
| Perfboard | 2 | 5 x 7 cm or 7 x 9 cm, double-sided | Stripboard |
| Female header pins | 4 strips | 2.54 mm, so the ESP32 stays removable | |
| Soldering kit | 1 | Iron, solder wire, flux and solder wick | |
| Heat-shrink and screws | 1 pack | Assorted tubing, M2 and M3 screws | |
| Enclosure | 1 | Small ABS project box, about 100 x 60 x 25 mm | 3D-printed case |

## Phase 1 build steps

1. Place the ESP32 DevKit V1 across the middle of the breadboard, over the centre gap.
2. Connect the OLED: VCC to 3V3, GND to GND, SDA to GPIO 21 and SCL to GPIO 22.
3. Add the five navigation buttons. One leg of each goes to its own pin (GPIO 13, 12, 14, 27 and 26) and the other leg goes to GND.
4. Add the PANIC button the same way on GPIO 25. Keep it apart from the navigation buttons so it is not pressed by accident.
5. Connect the buzzer's positive leg to GPIO 5 through a 220 ohm resistor, and its negative leg to GND.
6. Power the board from a laptop through the micro-USB port.
7. Flash the firmware as described in the [README](../README.md#build-and-flash).
8. Check each part: the boot beep, the splash screen, all five navigation buttons in the menu, and a 3-second hold on PANIC.

## Software used

| Tool | Used for |
|---|---|
| Arduino IDE | Writing and flashing the firmware |
| Wokwi | Simulating the ESP32, display and buttons before building |
| Fritzing | Breadboard wiring diagrams |
| KiCad | The final circuit board (phase 4) |
