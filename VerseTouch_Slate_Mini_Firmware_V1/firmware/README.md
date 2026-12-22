# VerseTouch Slate Mini — Arduino firmware V1

**Small screen. Smart living.**

Prototype firmware for an ESP32-S3 smart tabletop display. It is intentionally designed to match the module-level wiring schematic for Slate Mini V1.

**Status:** initial implementation. Reviewed against the intended GPIO assignments and library interfaces, but not compiled with the ESP32 toolchain or tested on hardware yet.

## Features

- Local clock and date synchronized by NTP over Wi-Fi.
- Optional DS3231 battery-backed RTC stores UTC time across power cuts.
- Local display remains usable if Wi-Fi drops. A cold boot without a valid RTC or network time is shown as unsynchronized.
- Current weather from Open-Meteo (temperature and a weather-condition icon), refreshed about every 15 minutes.
- Local web interface for editing messages, city label, weather coordinates, POSIX time zone and brightness.
- Settings saved in the ESP32's nonvolatile Preferences storage.
- Invalid or stale weather is marked rather than presented as fresh.
- Weather requests use TLS verification; no insecure HTTPS fallback.
- No secrets included.

## 1. Install Arduino libraries

In Arduino IDE:

1. Install the **esp32 by Espressif Systems** boards package (3.x).
2. Open **Library Manager** and install:
   - **GFX Library for Arduino** by Moon On Our Nation (Arduino_GFX_Library)
   - **RTClib** by Adafruit (and its Adafruit BusIO dependency)
   - **ArduinoJson** by Benoit Blanchon (version 7.x)
3. Select **ESP32S3 Dev Module** or the matching vendor board. For an actual N16R8 module, choose 16 MB flash and 8 MB Octal PSRAM when those options are available. Match flash/PSRAM settings to the board label.
4. Open `firmware/SlateMini/SlateMini.ino`.

## 2. Wire the hardware

The following are ESP32 GPIO numbers, not physical header pin indices.

| ESP32-S3 | ST7796 display breakout |
| --- | --- |
| 3V3 | VCC (only if the actual breakout supports 3.3 V power) |
| GND | GND |
| GPIO12 | SCLK |
| GPIO11 | MOSI |
| GPIO13 | MISO |
| GPIO10 | LCD_CS |
| GPIO14 | LCD_DC |
| GPIO15 | LCD_RST |
| GPIO16 | LCD_BL |
| GPIO17 | SD_CS |

| ESP32-S3 | DS3231 RTC |
| --- | --- |
| 3V3 | VCC |
| GND | GND |
| GPIO8 | SDA |
| GPIO9 | SCL |

- Use a suitable 5 V USB adapter to power the development board. Verify the regulator can supply the display/backlight and RTC. If not, power peripherals from a separate regulated 3.3 V rail with common ground, without tying separate regulator outputs together.
- The sketch assumes the display's BL input is an **active-high logic-level backlight control** with a driver on the breakout, not a bare LED terminal. Verify before connecting GPIO16, or add the appropriate backlight driver circuit.
- SD_CS is held high because the SD card is not used. Touchscreen pins are not used in this prototype.
- RTC I²C pull-ups must be compatible with 3.3 V logic. Use a battery type supported by the specific RTC module.
- Display orientation is set to landscape (rotation 1). If upside down, try rotation 3 in the display constructor.
- Disconnect power before wiring. Check actual module pinouts and current requirements.

## 3. Configure private settings

Copy `firmware/SlateMini/secrets.example.h` to `firmware/SlateMini/secrets.h`. Enter your own Wi-Fi name, password and unique settings password (at least 12 characters).

Live weather requires the trusted root CA certificate used to verify the server at `api.open-meteo.com`. Inspect the site's verified certificate chain using your trusted browser, obtain the appropriate root certificate from the trusted CA's official repository, and paste its PEM including BEGIN/END CERTIFICATE lines between the raw string delimiters in `WEATHER_ROOT_CA`. Replace the CA if the provider rotates its trust chain. Do not copy an unverified certificate or use insecure mode. With the CA left empty, the clock and message still work and the screen reports "Add weather CA".

The default city is Lagos (6.5244, 3.3792), using WAT (UTC+1). Local settings can subsequently change coordinates and time zone. The provider's free endpoint is for evaluation/prototyping; commercial deployment requires suitable provider terms and credentials.

## 4. Upload

- Connect the board using a data-capable USB cable.
- Select its serial port in Arduino IDE.
- Click **Verify**, resolve any board/library compatibility errors, then click **Upload**.
- Open Serial Monitor at 115200 baud.
- On first network connection, the IP will appear in Serial Monitor and on the display.

The sketch can also run without a private configuration file, using an offline display and any valid RTC time.

## 5. Edit messages from a phone

On the same trusted local Wi-Fi network, open the IP shown on Slate Mini (for example `http://192.168.1.42`). Sign in with username `admin` and your own settings password.

Change the message (up to 60 printable ASCII characters), city, coordinates, time zone and brightness, then tap Save settings. The display will update, and settings should survive a reboot.

The settings server uses HTTP digest authentication on a local HTTP connection, not HTTPS. Traffic is not encrypted; keep the device on a trusted LAN, do not expose port 80 to the Internet, and do not use it for confidential messages. A production unit needs a properly secured provisioning and settings interface.

## 6. Prototype verification checklist

- [ ] Compile with the exact ESP32 board configuration and libraries.
- [ ] Confirm color order and screen rotation; check backlight control.
- [ ] Verify valid time after NTP sync and RTC retention after power loss.
- [ ] Confirm real weather with correct coordinates and a verified CA.
- [ ] Confirm bad certificates or unavailable weather give an error.
- [ ] Verify message editor authentication and save persistence.
- [ ] Test loss and restoration of Wi-Fi.
- [ ] Confirm display supply current, regulator temperature and physical fit.

The weather fetch is synchronous, so the web interface and screen can pause briefly while the request completes. This is a V1 prototype limitation.

## Sources and attribution

- [Arduino_GFX documentation](https://github.com/moononournation/Arduino_GFX/wiki)
- [Arduino ESP32 time example](https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/Time/SimpleTime/SimpleTime.ino)
- [DS3231 RTClib example](https://github.com/adafruit/RTClib/blob/master/examples/ds3231/ds3231.ino)
- Weather data by [Open-Meteo](https://open-meteo.com/en/docs), subject to [provider terms and pricing](https://open-meteo.com/en/pricing).

Developed by **VerseTouch** — [@VerseTouch](https://x.com/VerseTouch).
