# Migration: Pro Micro RP2040 + GC9B72 360×360

## Goal

Replace ATmega32U4 + GC9A01 240×240 with **Pro Micro RP2040 (16 MB flash)** and **Estardyn/GoldenMorning GC9B72 2.1" 360×360**. Full cutover — no legacy envs.

## Hardware

| Item | Value |
|------|-------|
| MCU | RP2040, USB-C, COM (VID 2E8A), flash **16 MB** |
| Display | GC9B72, **360×360**, 4-wire SPI, VCC 3–5 V (use **3V3**) |
| Isolation | PC817 for RPM / SPEED / HB (12 V side → 3.3 V GPIO) |
| Gears | M178 switch→GND on GP2…GP8, common GND |

### Pin matrix (silk = GPIO)

**Bike edge (consecutive):**

| Signal | Path | GPIO |
|--------|------|------|
| RPM | M178.16 → PC817 → | GP0 |
| SPEED | M178.9? → PC817 → | GP1 |
| Gear 1…6 | M178.10…15 → | GP2…GP7 |
| Neutral | M178.2 → | GP8 |
| High beam | M178.4 → PC817 → | GP9 |
| GND | M178.1 | GND |

**Display edge (consecutive + MOSI pad):**

| GC9B72 | GPIO |
|--------|------|
| CS | GP12 |
| DC | GP13 |
| RST | GP14 |
| BL | GP15 |
| SCL | GP16 |
| SDA (MOSI) | GP18 |
| VCC / GND | 3V3 / GND |

GP17 = onboard LED (do not use for TFT). SDO/TE unused.

## Firmware

- PlatformIO: `earlephilhower` RP2040, flash 16 MB, env `promicro_rp2040`
- Display: in-tree `Adafruit_GC9B72` (Adafruit_SPITFT + xboot/MaliosDark init)
- UI canvas: CX/CY=180, defaults ×1.5 from 240 UI
- Constructor / preview: 360×360
- `source_mode`: RP2040 USB via TinyUSB/`Serial`; no AVR `USBSTA`
- EEPROM: `EEPROM.begin()` on RP2040; bump blob ver

## Docs

Update README + HARDWARE; keep photos in `docs/photos/hw-migration/`. Remove ATmega/GC9A01 as current hardware after code lands.
