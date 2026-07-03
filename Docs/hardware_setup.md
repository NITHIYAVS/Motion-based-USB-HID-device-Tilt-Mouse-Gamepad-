# Hardware Setup Guide

## Board: STM32F407G-DISC1 (MB997)

No external wiring is required — all peripherals (accelerometer, USB OTG,
LEDs, user button) are onboard.

---

## USB Connection

| Port | Connector | Purpose |
|------|-----------|---------|
| CN1  | Mini-USB  | ST-LINK (programming & debug) |
| CN5  | Micro-USB | USB OTG FS (HID Mouse — connect this to PC) |

> ⚠️ You need **both cables connected** during development:
> CN1 for flashing/debugging via ST-LINK, CN5 for the HID mouse to appear on PC.

---

## Jumper Settings (default — no changes needed)

| Jumper | Setting | Function |
|--------|---------|----------|
| JP1    | Closed  | Powers target MCU from ST-LINK 5V |
| JP2    | Open    | Not needed for this project |
| JP3    | Closed  | Connects ST-LINK to target SWD pins |

---

## LED Status Reference

| LED | Color | Pin | Meaning |
|-----|-------|-----|---------|
| LD4 | Green | PD12 | USB enumerated and connected |
| LD3 | Orange | PD13 | X-axis movement active |
| LD5 | Red | PD14 | Error state (rapid blink) |
| LD6 | Blue | PD15 | Button click active |

---

## On Boot Sequence

1. All LEDs OFF (INIT state)
2. Orange LED blinks slowly → waiting for USB enumeration
3. Green LED solid → USB connected, system idle
4. Tilt board → cursor moves
5. Press B1 (blue user button) → left click

---

## Schematic Reference

- Sheet 4 (Peripherals): LED and button connections
- Sheet 6 (USB_OTG_FS): USB connector and ESD protection
- Sheet 7 (MCU): SPI1 and full pin mapping
- Sheet 5 (Audio): Confirms SPI1 MEMS connections (PA5/PA6/PA7/PE3)
