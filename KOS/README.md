# KOS
RFID + OLED Demo on ESP32 (TTGO T7)

Scan a **loyalty card** to unlock the system, then scan items to display custom two-line messages on an **SSD1322 256×64 OLED**.  
Uses an **MFRC522** RFID reader and **U8x8lib** (text mode).

---

## Hardware

| Component | Description |
|------------|-------------|
| **MCU** | LilyGO TTGO T7 (ESP32) |
| **Display** | SSD1322 256×64 OLED (4-wire SPI, 3.3 V) |
| **Reader** | MFRC522 RFID (13.56 MHz, 3.3 V) |

---

## Wiring

### ESP32 ↔ Display (SSD1322)

| Signal | ESP32 Pin | Display Pin |
|---------|------------|-------------|
| **CS** | 26 | 16 (/CS) |
| **DC** | 21 | 14 (/DC) |
| **RESET** | 25 | 15 (/RES) |
| **SCLK** | 18 | 4 (D0) |
| **MOSI** | 23 | 5 (D1) |
| **3.3 V** | 3V3 | 2 (VBAT) |
| **GND** | GND | 1 (VSS) |

### ESP32 ↔ RFID Reader (MFRC522)

| Signal | ESP32 Pin |
|---------|------------|
| **SDA / SS** | 5 |
| **RST** | 22 |
| **SCK** | 18 (shared SPI) |
| **MOSI** | 23 (shared SPI) |
| **MISO** | 19 |
| **3.3 V** | 3V3 |
| **GND** | GND |

> OLED and reader share the same SPI bus but have separate CS lines.

---

## References

- RFID library: https://github.com/miguelbalboa/rfid
- TTGO T7 board: https://github.com/LilyGO/TTGO-T7-Demo
- Reader info: https://sph.ethz.ch/materials/product/5.1.32