# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**DarkZero** — ESP32-based multi-tool firmware (Flipper Zero style) for learning/experimentation. Built with PlatformIO + Arduino framework targeting `esp32dev` board.

### Hardware
- ESP32 DevKit (GPIO 2, 21, 22, 25, 26, 27, 32, 33)
- OLED SSD1306 128x64 I2C (0x3C) — SDA=21, SCL=22
- PN532 NFC/RFID module (I2C mode) — shares I2C bus, IRQ=27, RST=14
- IR LED (GPIO 26, 38kHz carrier, NEC protocol)
- 3 navigation buttons: UP=32, DOWN=33, OK=25 (INPUT_PULLUP to GND)
- Serial control fallback: W/U=up, S/D=down, Enter/O=select

## Build / Flash / Monitor Commands

```powershell
# Compile
pio run

# Flash to ESP32 (COM3 fixed in platformio.ini)
pio run --target upload

# Serial monitor (115200 baud)
pio device monitor --port COM3 --baud 115200

# Clean build
pio run --target clean
```

## Code Architecture

### Core Files
| File | Purpose |
|------|---------|
| `src/main.cpp` | Entry point: `setup()`/`loop()`, button/serial handling, action routing |
| `src/config.h` | All pin definitions, I2C addresses, PN532 transport mode (I2C) |
| `src/menu.h` / `menu.cpp` | Menu system: 3 pages (Main, IR, NFC), 5 visible rows, scroll, status line |
| `src/ir.h` / `ir.cpp` | NEC IR transmitter via LEDC PWM (38kHz) |
| `src/nfc.h` / `nfc.cpp` | PN532 wrapper — **currently minimal (stub)**; roadmap defines 9 phases |
| `src/wifi.h` | WiFi module interface (scan, connect, status) — header only |
| `src/bt.h` | Bluetooth module interface (BLE + Classic scan) — header only |

### Menu System
- **Pages**: `Main` → `Ir` / `Nfc`
- **Navigation**: UP/DOWN cycles with wrap, SELECT enters sub-page or triggers action, BACK returns to Main
- **Rendering**: SSD1306 via Adafruit_GFX, 5 rows visible, header shows page title + index/count
- **Status line**: bottom message updated on navigation/actions

### IR Implementation (`ir.cpp`)
- Uses ESP32 LEDC peripheral: channel 0, 38kHz, 8-bit resolution
- NEC protocol: 9ms mark / 4.5ms space header, 562µs bit marks, 1687µs (1) / 562µs (0) spaces
- Commands defined in `main.cpp`: Power (0x45), Vol+ (0x46), Vol- (0x15) at address 0x00

### NFC Status
**Currently a stub** — `nfc.cpp` only contains `// Test`. The `roadmaps/NFC_ROAD.md` defines 9 implementation phases:
1. **Base** (done): PN532 init, firmware detect, SAMConfig, tag scan, type ID
2. **NDEF Complete**: Text, Smart Poster, vCard, AAR, MAD read
3. **Advanced Cloning**: Full Classic/NTAG dump & write, Magic Card UID rewrite, cross-type clone
4. **Key Cracking**: 64+ key dict, nested/darkside/hardnested/parity attacks, replay, offline dict
5. **Emulation**: Classic, NTAG, Payment (EMV AIDs), Transit (Oyster/Suica), persistent, configurable
6. **Relay Attack**: Local proxy, WiFi/BT tunnel between 2 ESP32s, encryption, latency compensation
7. **FeliCa (Type 3)**: IDm/PMm read, block read/write, emulation
8. **DESFire/ISO14443-4**: RATS/PPS, APDU, GetAppIDs, Auth, downgrade attack
9. **Utilities**: Hex dump, LittleFS save/load, tag diff, raw block editor, block browser, APDU fuzzing, sniffer

Each new NFC function needs: declaration in `nfc.h`, implementation in `nfc.cpp`, `MenuAction` enum value in `menu.h`, menu item + route in `menu.cpp`/`main.cpp`.

## Key Conventions

- **Namespaces**: `Menu`, `Ir`, `Nfc`, `WiFiModule`, `Bt`
- **Serial logging**: 115200 baud, `Serial.printf` with contextual info
- **Pin constants**: All in `config.h` — never hardcode pins elsewhere
- **Menu actions**: `enum class MenuAction : uint8_t` in `menu.h`
- **Button debounce**: 180ms minimum interval in `main.cpp::buttonPressed()`
- **I2C**: 100kHz, 50ms timeout, shared bus for OLED + PN532

## Development Notes

- **No battery/power code** — USB only for now (see `FASES.md`, `PROTOTIPO_ESP32_V1_CODEX.md`)
- **CC1101 (SubGHz)** — architecture prepared in pinout (GPIO 5,18,19,23,4/34) but not implemented
- **Roadmaps** in `roadmaps/` directory: `NFC_ROAD.md`, `WIFI_ROAD.md`, `BT_ROAD.md`, `IR_ROAD.md`, `SUBGHZ_ROAD.md`, `POWER_ROAD.md`
- **Goals** in `goals/`: `GOAL_NFC.md`, `GOAL_WIFI.md`, `GOAL_BT.md` — UltraCode-style autonomous implementation specs
- **Phase tracking** in `FASES.md` — current state, checkpoints, wiring diagrams

## Current State (from FASES.md)

**Completed**: PlatformIO project, OLED init + menu, serial navigation, IR placeholder, PN532 placeholder, config.h pinout
**Pending**: Physical buttons (need hardware), NFC implementation (phases 2-9), WiFi/BT modules, IR driver transistor, battery power chain