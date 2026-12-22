# VerseTouch Slate Mini

**Small screen. Smart living.**

Slate Mini is a compact, Wi-Fi-enabled tabletop display by VerseTouch, designed to bring useful everyday information into a single, glanceable screen. Built for desks, bedside tables, offices and hospitality spaces, it combines a minimalist design with practical smart features.

> Project status: Concept / prototype planning. Hardware and firmware have not yet been built or tested.

## Features planned for V1

- **Clock and date:** Automatically synchronized over Wi-Fi, with configurable time zone.
- **Weather:** Current temperature and conditions for a user-selected city.
- **Custom messages:** Change greetings, reminders, motivational quotes or announcements from a phone through a local web interface.
- **Personalization:** Adjustable brightness and simple display themes.
- **Compact design:** A tilted, pale-blue enclosure with USB-C power.

## Product concept

The proposed device uses a landscape screen in a rounded, wedge-shaped enclosure. The screen presents the time and weather at the top, with a customizable message below.

| Specification | Proposed target |
| --- | --- |
| Microcontroller | ESP32-S3 |
| Display | 3.5-inch SPI color TFT, approximately 480 × 320 pixels |
| Connectivity | 2.4 GHz Wi-Fi |
| Power | 5 V via USB-C |
| Enclosure | 3D-printed polymer, pale blue |
| Approximate enclosure size | 90 × 60 × 35 mm (W × H × D) |

Final dimensions, display controller, pin assignments and power requirements depend on component selection and physical fit testing.

## How it will work

1. The ESP32 connects to the user's Wi-Fi network.
2. The device synchronizes its clock using NTP.
3. A weather API retrieves conditions for the selected city at a configurable interval.
4. The display renders the clock, weather and saved message.
5. A local, access-controlled web interface lets the user adjust message, city, time zone and brightness from a phone.

The prototype should retain the last message in nonvolatile storage and function with the last synchronized time while powered during a temporary internet outage. After a power loss without internet, it will need to indicate that time is not synchronized unless a real-time clock is added. Stale weather is labeled with the last successful update.

## Prototype components

- ESP32-S3 development board
- Compatible 3.5-inch SPI TFT display module
- USB-C 5 V power supply and suitable cable
- Jumper wires or prototype PCB
- 3D-printed enclosure and mounting hardware
- Optional battery-backed real-time clock for offline timekeeping

## Planned software

- Arduino-compatible ESP32 firmware (C++)
- Display driver compatible with the selected TFT controller
- Wi-Fi provisioning and local settings interface
- NTP time synchronization
- HTTPS weather API client with certificate verification
- Persistent settings storage

Do not commit Wi-Fi credentials or API keys to the repository. Any local settings interface should require authentication and should not be exposed directly to the internet.

## Development roadmap

- [x] Define product concept and target user experience
- [x] Develop initial visual concept
- [ ] Select display and microcontroller modules
- [ ] Build a breadboard prototype
- [ ] Implement clock, weather and custom message display
- [ ] Develop phone-based configuration
- [ ] Design and print the enclosure
- [ ] Test power, connectivity, readability and reliability
- [ ] Assemble and document the V1 prototype

## Planned repository structure

```text
VerseTouch-Slate-Mini/
├── README.md
├── firmware/       # ESP32 source code
├── hardware/       # Schematics and component list
├── enclosure/      # CAD and 3D print files
└── docs/           # Assembly and setup documentation
```

Only this README is included at the concept stage. The remaining directories will be added as the prototype develops.

## About VerseTouch

VerseTouch is a technology initiative focused on innovative hardware, intelligent software, AI and IoT solutions.

Founded by Joshua Fanibuyan Opeyemi.

Follow the project: [X / Twitter](https://x.com/VerseTouch) · [Instagram](https://www.instagram.com/versetouch)

---

© VerseTouch. A software and hardware license has not yet been selected.
