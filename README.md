# IKKACHI

**A mini Flipper Zero-style pocket tool, built on an ESP32.**

[![Compile firmware](https://github.com/irfan-36/ikkachi/actions/workflows/compile.yml/badge.svg)](https://github.com/irfan-36/ikkachi/actions/workflows/compile.yml)

IKKACHI is a handheld gadget with an OLED screen and six buttons. It combines everyday tools (clock, stopwatch, IR remote, NFC tags, UPI QR code) with hands-on network security tools that spot Wi-Fi attacks and check whether a network is safe to join.

I am building it to learn embedded systems, wireless networking and practical security.

> **Status: work in progress.** Firmware v0.3 runs the menu system, the clock, Wi-Fi setup and the PANIC button demo. The security tools come next; on the device they still show "Coming soon".

<p align="center">
  <img src="docs/images/menu-icons.png" width="480" alt="Icon concept for the nine menu categories">
</p>
<p align="center">
  <i>Icon concept for the nine menu categories. The current firmware shows text labels.</i>
</p>

## What works today

| Feature | What it does |
|---|---|
| Boot and splash | Boot screen with a beep, then a pixel-art skull splash. OK opens the menu. |
| Home menu | A 3 x 3 grid of nine categories, moved with the four direction buttons. |
| ChronoCore | Clock screen. It is a software clock for now and starts at 12:00 on each boot. |
| Display Config | Settings screen for the dim and screen-off times. The values are not applied to the screen yet. |
| Device Info | Board, firmware version and display type. |
| Wi-Fi Status | Network name, IP address and signal strength. OK reconnects. |
| Add Network (Phone) | Starts an `Ikkachi-Setup` hotspot with a setup page, so you can enter Wi-Fi details from a phone. |
| Add Network (Manual) | On-device keyboard for typing the network name and password with the buttons. |
| Auto-Connect | Joins the saved network when you leave the splash screen. Can be switched off. |
| PANIC button | Hold for 3 seconds: progress bar, alarm beeps and an "SOS triggered" screen. This is a demo and sends nothing yet. |

Wi-Fi details and the auto-connect setting are saved in the ESP32's flash, so they survive a restart.

## What is planned

| Menu | Planned tools |
|---|---|
| SENTINEL | Guard mode that warns about evil-twin access points, deauth floods and router MAC spoofing. A Wi-Fi safety check before you join a network. A phishing-link checker. A scan for unknown devices and cameras on the network you joined. |
| GHOST OPS | Stealth mode that randomises the device's own MAC address. A permission-gated audit of your own network. |
| SIGNALJACK | Learn and replay infrared remote codes. Replay a 433 MHz fixed-code signal from your own gate remote. |
| NFC & ID | Read NFC tags, write a profile tag with your links, and show a UPI QR code. |
| SAFETY | PANIC button that emails your location to saved contacts. |
| EXTRAS | Weather, air quality, world clock and currency rates. |

The full list, with the status of every feature, is in [docs/ROADMAP.md](docs/ROADMAP.md).

## Hardware

Phase 1 needs only a few parts:

- ESP32 DevKit V1
- 0.96 inch SSD1306 OLED, 128 x 64, I2C
- 6 push buttons (5 for navigation, 1 for PANIC)
- Buzzer
- Breadboard, jumper wires and a micro-USB data cable

```mermaid
flowchart LR
    OLED["SSD1306 OLED<br>128 x 64"]
    NAV["5 navigation buttons"]
    PANIC["PANIC button"]
    ESP["ESP32 DevKit V1"]
    BUZ["Buzzer"]

    NAV -- "GPIO 13, 12, 14, 27, 26" --> ESP
    PANIC -- "GPIO 25" --> ESP
    ESP -- "I2C: SDA 21, SCL 22" --> OLED
    ESP -- "GPIO 5" --> BUZ
```

| Part | ESP32 pin | Notes |
|---|---|---|
| OLED SDA | GPIO 21 | I2C data |
| OLED SCL | GPIO 22 | I2C clock |
| OLED VCC / GND | 3V3 / GND | I2C address `0x3C` |
| Button UP | GPIO 13 | Other leg to GND |
| Button DOWN | GPIO 12 | Other leg to GND |
| Button LEFT | GPIO 14 | Other leg to GND |
| Button RIGHT | GPIO 27 | Other leg to GND |
| Button OK | GPIO 26 | Other leg to GND |
| Button PANIC | GPIO 25 | Other leg to GND, kept apart from the others |
| Buzzer + | GPIO 5 | Through a 220 ohm resistor |

The buttons use the ESP32's internal pull-up resistors, so they need no extra parts.

The parts for every phase and the build steps are in [docs/HARDWARE.md](docs/HARDWARE.md).

## Build and flash

With the Arduino IDE:

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software).
2. In **Boards Manager**, install **esp32** by Espressif Systems.
3. In **Library Manager**, install **Adafruit SSD1306** and **Adafruit GFX Library**. Accept the Adafruit BusIO dependency.
4. Open `firmware/ikkachi/ikkachi.ino`.
5. Choose **Tools > Board > DOIT ESP32 DEVKIT V1** and pick the port.
6. Click **Upload**.

With the command line:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 firmware/ikkachi
arduino-cli upload  --fqbn esp32:esp32:esp32doit-devkit-v1 -p <PORT> firmware/ikkachi
```

Every push that changes the firmware is compiled by GitHub Actions with these versions:

| Component | Version |
|---|---|
| ESP32 Arduino core | 4.0.0 and 3.3.12 |
| Adafruit SSD1306 | 2.5.18 |
| Adafruit GFX Library | 2.0.0 |
| Adafruit BusIO | 1.17.4 |

On core 4.0.0 the sketch uses about 1.04 MB, which is 79% of the default program space.

## Using it

| Button | Action |
|---|---|
| UP, DOWN, LEFT, RIGHT | Move around the home grid. UP and DOWN move through lists. |
| OK | Open the selected item. |
| LEFT | Go back. |
| PANIC, held for 3 seconds | Start the SOS demo. |

The device returns to the splash screen after 20 seconds without a button press.

**Add a Wi-Fi network from a phone**

1. Open **NETCONFIG > Add Net (Phone)** on the device.
2. On the phone, join the Wi-Fi network `Ikkachi-Setup`.
3. Open any website, or go to `192.168.4.1`.
4. Enter the network name and password, then tap **Save**.

**Add a Wi-Fi network on the device**

Open **NETCONFIG > Add Net (Manual)**. LEFT and RIGHT pick a character and OK adds it. UP switches capital letters and DOWN deletes. Choose `>` to confirm the name, then type the password and choose `>` again.

## Known limitations

- The `Ikkachi-Setup` hotspot has no password and its setup page uses plain HTTP. Someone nearby could join it or read what is sent while it is on. A protected setup hotspot is planned.
- The saved Wi-Fi password is stored unencrypted in the ESP32's flash.
- Only one Wi-Fi network can be saved.
- The clock resets on every boot. A DS3231 real-time clock is planned.
- The battery level in the status bar is a placeholder.

## Responsible use

IKKACHI is a learning project. Its security tools are designed to listen only to what is already broadcast publicly, or to run on networks and devices that you own or have permission to test. Do not use it on other people's networks, remotes or tags.

## Roadmap

| Phase | Goal | Status |
|---|---|---|
| 1 | Display, buttons, menu, clock, Wi-Fi and PANIC on a breadboard | In progress |
| 2 | Battery, charging and USB-C power | Planned |
| 3 | NFC and infrared remote | Planned |
| 4 | Soldered board and enclosure | Planned |

The security tools are software, so they are added one at a time alongside these phases.

## Repository layout

```
firmware/ikkachi/   Arduino sketch for the ESP32
docs/HARDWARE.md    Parts for every phase, pin map and build steps
docs/ROADMAP.md     Every feature with its status
docs/images/        Images used in the documentation
```

## License

Released under the [MIT License](LICENSE).

IKKACHI is an independent hobby project. It is not affiliated with or endorsed by Flipper Devices Inc. "Flipper Zero" is a trademark of Flipper Devices Inc. and is mentioned only to describe the kind of device this is.
