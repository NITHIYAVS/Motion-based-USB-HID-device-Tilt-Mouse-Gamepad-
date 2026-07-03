# STM32F407 Motion-Based USB HID Tilt Mouse 🖱️

[![Platform](https://img.shields.io/badge/Platform-STM32F407G--DISC1-blue)](https://www.st.com/en/evaluation-tools/stm32f4discovery.html)
[![Language](https://img.shields.io/badge/Language-C-brightgreen)](https://en.wikipedia.org/wiki/C_(programming_language))
[![IDE](https://img.shields.io/badge/IDE-STM32CubeIDE-red)](https://www.st.com/en/development-tools/stm32cubeide.html)
[![License](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)
[![Status](https://img.shields.io/badge/Status-Active-success)]()

> **Plug in the board, tilt it — watch your cursor move. No drivers needed.**

A bare-metal + HAL firmware project that turns the STM32F407G-DISC1 Discovery board into a **USB HID mouse**, using its onboard **LIS3DSHTR MEMS accelerometer** to translate physical tilt into real-time cursor movement — recognized natively by any PC/Mac/Linux machine without installing any driver.

---

## 📽️ Demo

```
Tilt Forward  → Cursor moves UP
Tilt Backward → Cursor moves DOWN
Tilt Left     → Cursor moves LEFT
Tilt Right    → Cursor moves RIGHT
Press B1 (User Button, PA0) → Left Click
```

---

## 🎯 Why This Project?

Traditional input devices require hand dexterity. This project demonstrates the core technology behind:

| Use Case | Industry |
|----------|----------|
| Assistive HMI for motor-impaired users | Medical / Accessibility |
| Hands-free cursor control for surgeons | Healthcare |
| Motion-based game controller | Gaming / XR |
| Wrist-worn industrial HMI | Industrial Automation |
| Drone / Robot teleoperation joystick | Robotics |

---

## 🔧 Hardware

| Component | Details |
|-----------|---------|
| MCU Board | STM32F407G-DISC1 (MB997) |
| MCU | STM32F407VGT6 (Cortex-M4, 168 MHz) |
| Accelerometer | LIS3DSHTR (onboard, SPI1) |
| USB | Micro-USB CN5 connector (USB OTG FS) |
| User Button | B1 (PA0) — used as left click |
| LEDs | LD3 (PD13 Orange), LD4 (PD12 Green), LD5 (PD14 Red), LD6 (PD15 Blue) |

### Pin Mapping

```
LIS3DSHTR (Accelerometer) ←→ STM32F407
──────────────────────────────────────
SCK  (SPI1_SCK)  →  PA5
MOSI (SPI1_MOSI) →  PA7
MISO (SPI1_MISO) →  PA6
CS   (Chip Select)→  PE3
INT1             →  PE0
INT2             →  PE1

USB OTG FS ←→ STM32F407
────────────────────────
D+  → PA12
D-  → PA11
ID  → PA10
VBUS→ PA9

User Button → PA0
```

---

## 🏗️ Project Architecture

```
stm32f407-tilt-mouse/
│
├── Core/
│   ├── Inc/
│   │   └── main.h              # Top-level includes and defines
│   └── Src/
│       └── main.c              # Application entry point & main loop
│
├── Drivers/
│   └── LIS3DSH/
│       ├── Inc/
│       │   └── lis3dsh.h       # LIS3DSHTR register map & API
│       └── Src/
│           └── lis3dsh.c       # SPI driver for accelerometer
│
├── Signal_Filter/
│   ├── Inc/
│   │   └── signal_filter.h     # Filter API (moving avg, deadzone, LPF)
│   └── Src/
│       └── signal_filter.c     # Signal processing implementation
│
├── USB_HID/
│   ├── Inc/
│   │   └── usb_hid_mouse.h     # USB HID mouse API & report structure
│   └── Src/
│       └── usb_hid_mouse.c     # HID descriptor, endpoint, report logic
│
└── Docs/
    ├── hardware_setup.md       # Wiring & jumper configuration
    └── usb_hid_descriptor.md  # HID descriptor breakdown & explanation
```

---

## 🧠 Firmware Architecture (Layer Model)

```
┌─────────────────────────────────────────┐
│           APPLICATION LAYER             │  main.c
│   (State machine, button handling,      │
│    LED feedback, mode switching)        │
├─────────────────────────────────────────┤
│         SIGNAL PROCESSING LAYER         │  signal_filter.c
│   (Moving average, low-pass filter,     │
│    dead zone, sensitivity scaling)      │
├──────────────────┬──────────────────────┤
│   SENSOR LAYER   │     USB HID LAYER    │  lis3dsh.c / usb_hid_mouse.c
│  (SPI1 driver,   │  (HID descriptor,    │
│   register R/W,  │   endpoint config,   │
│   self-test)     │   report packing)    │
├──────────────────┴──────────────────────┤
│            HARDWARE (STM32F407)         │  CMSIS / HAL Peripheral Drivers
└─────────────────────────────────────────┘
```

---

## ⚙️ Key Technical Features

- **SPI1 Driver** — Full register-level communication with LIS3DSHTR (read/write, multi-byte burst read)
- **USB HID Mouse** — Custom HID report descriptor, USB FS device enumeration (no external USB IC needed)
- **Signal Filtering** — Moving average filter + configurable dead zone to eliminate jitter/drift
- **Low-Pass Filter** — IIR (Infinite Impulse Response) software filter for smooth cursor motion
- **LED Status Indicators** — Visual feedback for USB connection state and active axis movement
- **State Machine** — Clean main loop with defined states (INIT, IDLE, ACTIVE, ERROR)
- **Self-Test** — LIS3DSHTR built-in self-test verification at startup

---

## 🚀 Getting Started

### Prerequisites

- STM32CubeIDE (version 1.12 or higher)
- STM32CubeF4 firmware package (auto-downloaded by CubeIDE)
- STM32F407G-DISC1 board
- Micro-USB cable (for CN5 — USB OTG, **not** the ST-LINK CN1 port)
- Mini-USB cable (for CN1 — ST-LINK programming/debug)

### Build & Flash

```bash
# Clone the repository
git clone https://github.com/yourusername/stm32f407-tilt-mouse.git

# Open STM32CubeIDE
# File → Import → Existing Projects into Workspace
# Select the cloned folder
# Build: Project → Build All (Ctrl+B)
# Flash: Run → Debug (F11) or Run → Run (Ctrl+F11)
```

### Usage

1. Flash firmware via the **mini-USB CN1** (ST-LINK) port
2. Connect a **micro-USB cable to CN5** (the USER USB port)
3. PC will recognize the board as a USB HID Mouse — no driver needed
4. Tilt the board to move cursor
5. Press **B1 (blue user button)** for left click
6. LEDs indicate:
   - **LD4 (Green)** — USB enumerated successfully
   - **LD3 (Orange)** — X-axis movement active
   - **LD5 (Red)** — Y-axis movement active
   - **LD6 (Blue)** — Button click active

---

## 📐 Signal Processing Pipeline

```
Raw Accel Data (12-bit, ±2g)
         │
         ▼
  [Moving Average Filter]   ← Reduces high-frequency noise
  (Window size = 8 samples)
         │
         ▼
  [Dead Zone Check]         ← Ignores micro-movements < threshold
  (Threshold = ±50 LSB)
         │
         ▼
  [Low-Pass IIR Filter]     ← Smooths cursor motion
  (α = 0.3)
         │
         ▼
  [Sensitivity Scaling]     ← Maps accel range to mouse speed
  (Scale factor = configurable)
         │
         ▼
  USB HID Mouse Report      ← Sent to PC every 10ms
  (dx, dy, buttons)
```

---

## 📊 Performance

| Metric | Value |
|--------|-------|
| Accelerometer ODR | 400 Hz |
| USB HID Report Rate | 100 Hz (every 10ms) |
| Filter Window Size | 8 samples |
| Dead Zone Threshold | ±50 LSB (~0.05g) |
| Cursor Speed (max) | Configurable (default: 10 px/report) |
| Latency (accel → cursor) | ~15 ms |

---

## 🧪 Testing

- [x] USB enumeration verified on Windows 10/11, Ubuntu 22.04, macOS 13
- [x] LIS3DSHTR self-test passes at startup (LD4 solid green = pass)
- [x] Cursor movement verified in all 4 axes
- [x] Button click verified
- [x] No driver installation required on any tested OS

---

## 📚 References

- [LIS3DSHTR Datasheet](https://www.st.com/resource/en/datasheet/lis3dsh.pdf)
- [STM32F407 Reference Manual (RM0090)](https://www.st.com/resource/en/reference_manual/rm0090-stm32f405415-stm32f407417-stm32f427437-and-stm32f429439-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- [USB HID Specification](https://www.usb.org/hid)
- [STM32F407G-DISC1 User Manual (UM1472)](https://www.st.com/resource/en/user_manual/um1472-discovery-kit-with-stm32f407vg-mcu-stmicroelectronics.pdf)

---

## 👤 Author

**Your Name**
- LinkedIn: [linkedin.com/in/yourprofile](https://linkedin.com/in/yourprofile)
- GitHub: [github.com/yourusername](https://github.com/yourusername)

---

## 📄 License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
