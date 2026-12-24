# IKKACHI roadmap

Every feature and where it stands. The firmware version described here is v0.3.

| Status | Meaning |
|---|---|
| Done | Works in the current firmware |
| Partly | A first version exists; the rest is listed in the notes |
| Planned | Menu entry exists and shows "Coming soon", or the hardware is not built yet |

## Build phases

| Phase | Goal | Status |
|---|---|---|
| 1 | Display, buttons, menu, clock, Wi-Fi and PANIC on a breadboard | In progress |
| 2 | Battery, charging and USB-C power | Planned |
| 3 | NFC and infrared remote | Planned |
| 4 | Soldered board and enclosure | Planned |

The security tools are software, so they are added one at a time alongside these phases.

## Features by menu

### 1. SYSTEM

| Feature | Status | Notes |
|---|---|---|
| Display Config | Partly | The settings screen works. Applying the dim and screen-off times to the display is still to do. |
| Battery Status | Planned | Battery percentage from a voltage divider on an ADC pin, and charging state from the TP4056 charger. |
| Device Info | Done | Board, firmware version and display type. |

### 2. UTILITIES

| Feature | Status | Notes |
|---|---|---|
| ChronoCore | Partly | The clock screen runs from a software clock. A DS3231 real-time clock, the date and a set-clock screen are still to do. |
| Timer | Planned | Stopwatch with lap times. |

### 3. SIGNALJACK

| Feature | Status | Notes |
|---|---|---|
| IR Remote | Planned | Learn codes from a TV or AC remote with a TSOP receiver, then replay them through an IR LED. |
| GateKey | Planned | Capture and replay a 433 MHz fixed-code signal from your own gate remote. Works with fixed-code systems only. |

### 4. NFC & ID

| Feature | Status | Notes |
|---|---|---|
| TagReader | Planned | Read an NFC tag with a PN532 module and email the details over Wi-Fi. |
| MyTag | Planned | Write your contact and social links to a blank NFC tag. |
| PayLink | Planned | Show a UPI QR code on the screen. |

### 5. SAFETY

| Feature | Status | Notes |
|---|---|---|
| PANIC (SOS) | Partly | The 3-second hold, progress bar and alarm work as a demo. Finding the location from nearby Wi-Fi and emailing it to saved contacts is still to do. |
| TraceRequest | Planned | Email a one-time link to a friend. If they open it and allow location access in their browser, their location is sent back. |

### 6. NETCONFIG

| Feature | Status | Notes |
|---|---|---|
| Wi-Fi Status | Done | Network name, IP address and signal strength, with reconnect. |
| Add Network (Phone) | Done | `Ikkachi-Setup` hotspot with a setup page. A password-protected hotspot is still to do. |
| Add Network (Manual) | Done | On-device keyboard. |
| Auto-Connect | Done | Joins the saved network on start. Saving several networks and choosing the strongest is still to do. |

### 7. SENTINEL

Passive tools: they only listen to what is already broadcast, or look at the network the device has joined.

| Feature | Status | Notes |
|---|---|---|
| SENTINEL (Guard Mode) | Planned | Runs in the background and warns about evil-twin access points, deauth floods and router MAC spoofing. |
| GhostScan | Planned | Counts nearby devices from their Wi-Fi probe requests, with manufacturer and signal strength. Connects to nothing. |
| NetAudit | Planned | Checks visible Wi-Fi networks for open or weak encryption and for duplicate names before you join one. |
| LinkTrace | Planned | Expands shortened links and flags look-alike domains. |
| EyeSpy | Planned | Lists the devices on the network you joined and flags the ones that look like cameras. |

### 8. GHOST OPS

| Feature | Status | Notes |
|---|---|---|
| GHOST | Planned | Stealth mode: randomises the device's own MAC address, broadcasts no network name and turns off Bluetooth advertising. |
| BreachTest | Planned | A permission-gated audit of your own network: devices, common open ports, default router passwords and Wi-Fi encryption strength, with a simple risk report. |

### 9. EXTRAS

| Feature | Status | Notes |
|---|---|---|
| SkyLine | Planned | Weather, air quality, a world clock and currency rates to Indian rupees. |

## Device and hardware

| Feature | Status | Notes |
|---|---|---|
| OLED display and six buttons | Done | Five navigation buttons and one PANIC button. |
| Buzzer feedback | Done | Beeps on boot, selection and PANIC. |
| On-device keyboard | Done | Used for Wi-Fi names and passwords. |
| Power switch | Planned | Phase 2. |
| Rechargeable battery | Planned | Phase 2. |
| USB-C charging | Planned | Phase 2. |
| Battery and charging indicators | Planned | Phase 2. The status bar shows a placeholder for now. |
| Soldered board and enclosure | Planned | Phase 4. |

## Parked for later

- USB device inspector (needs an ESP32-S3)
- RF hidden-camera detector
- RC car control
- Rotary-encoder wheel for navigation

## Ground rules for the security tools

- A tool that reads from someone else's device either listens passively to what is already broadcast, or asks for consent before it logs anything.
- GateKey and BreachTest are only for devices and networks you own or have permission to test.
- Real, explainable techniques come first: manufacturer lookup, port checks and evil-twin detection.
