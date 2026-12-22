# VerseTouch Slate Mini — Bill of Materials (V1)

Small screen. Smart living.

**Status:** Proposed prototype BOM. Component compatibility, power budget and enclosure dimensions must be verified during assembly.

## Core components

| Component | Recommended specification | Quantity | Purpose |
| --- | --- | ---: | --- |
| Microcontroller | ESP32-S3 N16R8 development board, USB-C preferred, 16 MB flash and 8 MB PSRAM | 1 | Wi-Fi, screen rendering, clock and message management |
| Display | 3.5-inch IPS TFT, 480 × 320, SPI, ST7796S, 3.3 V-compatible logic | 1 | Time, weather and custom messages |
| Power adapter | Regulated 5 V, 2 A USB adapter | 1 | Prototype power |
| USB cable | Data-capable cable matching the board and adapter | 1 | Programming and power |
| Breadboard | Solderless prototyping board | 1 | Initial circuit assembly |
| Jumper wires | Male-to-male, male-to-female, female-to-female | 1 assorted pack | Circuit connections |
| RTC module | DS3231 I²C module with compatible backup battery | 1 | Offline time retention; recommended but not required |
| Enclosure | Custom pale-blue PLA+ 3D print | 1 | Compact tabletop housing |
| Mounting hardware | Screws/standoffs sized to the selected boards | 1 set | Secure assembly |

## Optional upgrades

| Component | Quantity | Purpose |
| --- | ---: | --- |
| BH1750 ambient light sensor | 1 | Automatic brightness |
| BME280 sensor | 1 | Indoor temperature, humidity and pressure |
| Tactile push buttons | 2 | Manual brightness or display control |
| Perfboard | 1 | Permanent prototype wiring after breadboard testing |
| Touch-capable TFT version | 1 (instead of standard TFT) | Direct on-screen interaction |

## Purchase checklist

- [ ] ESP32-S3 N16R8 board
- [ ] 3.5-inch SPI TFT breakout module
- [ ] DS3231 RTC module and compatible backup battery
- [ ] 5 V / 2 A USB adapter
- [ ] Data-capable USB cable
- [ ] Breadboard
- [ ] Assorted jumper wires
- [ ] Enclosure filament and mounting hardware (after fit testing)

## System architecture

```mermaid
flowchart TD
    W[Internet: weather API and NTP] -->|Wi-Fi| E[ESP32-S3]
    P[Phone: local settings interface] <-->|Wi-Fi| E
    R[DS3231 RTC] <-->|I2C| E
    E -->|SPI| D[3.5-inch TFT display]
    U[5 V USB power] --> E
```

## Software requirements

- Arduino IDE and ESP32 board support
- TFT_eSPI or LovyanGFX configured for the selected display
- Wi-Fi and HTTPS client libraries
- NTP clock synchronization
- Weather API for a user-selected location
- Local authenticated web interface and nonvolatile settings storage

## Compatibility and assembly notes

- Choose a ready-to-wire display breakout supporting SPI, not a bare LCD requiring an additional controller PCB. Verify the exact module pinout and power requirements before buying.
- The ESP32 uses 3.3 V logic. Never apply 5 V logic directly to its GPIO pins. Ensure the display and RTC are compatible; use level shifting where needed.
- Power the prototype through USB and size the display power rail according to the actual backlight current. Do not assume the board's 3.3 V regulator can supply every peripheral. All connected modules must share a common ground.
- Select an RTC module designed for the intended backup cell; do not use a non-rechargeable coin cell in a charging circuit. The RTC battery maintains time, not the main display.
- Touch functionality, indoor sensors, a custom PCB and a rechargeable main battery are not required for V1.
- Verify actual board dimensions, connector clearance and antenna clearance before printing the enclosure. The initial 90 × 60 × 35 mm design is a target only.
- Do not commit Wi-Fi passwords or API secrets to GitHub.

## Suggested build order

1. Verify that the ESP32 can connect to Wi-Fi.
2. Bring up the TFT with a test screen.
3. Implement the clock and weather UI.
4. Add the custom-message configuration interface.
5. Add the RTC and test power interruptions.
6. Measure the complete assembly and design the enclosure.

## References

- [ESP32-S3 DevKitC-1 hardware guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [Example SPI ST7796S 3.5-inch display documentation](https://www.waveshare.com/wiki/3.5inch_Capacitive_Touch_LCD)
- [DS3231 RTC documentation](https://www.analog.com/en/products/ds3231.html)

The referenced TFT is an example of the interface and controller, not a final selected part.

---

Developed by **VerseTouch** · [X / Twitter](https://x.com/VerseTouch)
