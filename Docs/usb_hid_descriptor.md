# USB HID Descriptor Explained

This document explains how the USB HID Mouse descriptor works in this project,
so you can discuss it confidently in a technical interview.

---

## What Is a HID Descriptor?

A HID (Human Interface Device) descriptor is a data structure sent to the USB
host during enumeration that tells the host:
- What kind of device this is (mouse, keyboard, gamepad)
- What data it sends (buttons, X movement, Y movement)
- How that data is formatted (bit widths, signed/unsigned, ranges)

The host reads this descriptor and automatically creates the right driver — no
custom driver installation needed.

---

## Mouse Report Descriptor (Standard 3-button mouse)

```c
static const uint8_t HID_MOUSE_ReportDesc[] =
{
    0x05, 0x01,  // Usage Page (Generic Desktop Controls)
    0x09, 0x02,  // Usage (Mouse)
    0xA1, 0x01,  // Collection (Application)

        0x09, 0x01,  //   Usage (Pointer)
        0xA1, 0x00,  //   Collection (Physical)

            // --- BUTTONS (3 buttons, 1 bit each, then 5 padding bits) ---
            0x05, 0x09,  //     Usage Page (Button)
            0x19, 0x01,  //     Usage Minimum (Button 1 = Left Click)
            0x29, 0x03,  //     Usage Maximum (Button 3 = Middle Click)
            0x15, 0x00,  //     Logical Minimum (0 = not pressed)
            0x25, 0x01,  //     Logical Maximum (1 = pressed)
            0x95, 0x03,  //     Report Count (3 buttons)
            0x75, 0x01,  //     Report Size  (1 bit each)
            0x81, 0x02,  //     Input (Data, Variable, Absolute)

            0x95, 0x01,  //     Report Count (1 padding field)
            0x75, 0x05,  //     Report Size  (5 bits padding → total = 8 bits = 1 byte)
            0x81, 0x03,  //     Input (Constant) ← padding bits

            // --- X/Y MOVEMENT (2 axes, 8-bit signed each) ---
            0x05, 0x01,  //     Usage Page (Generic Desktop)
            0x09, 0x30,  //     Usage (X axis)
            0x09, 0x31,  //     Usage (Y axis)
            0x15, 0x81,  //     Logical Minimum (-127)
            0x25, 0x7F,  //     Logical Maximum (+127)
            0x75, 0x08,  //     Report Size (8 bits each)
            0x95, 0x02,  //     Report Count (2 axes)
            0x81, 0x06,  //     Input (Data, Variable, Relative) ← RELATIVE = delta

            // --- SCROLL WHEEL (1 axis, 8-bit signed) ---
            0x09, 0x38,  //     Usage (Wheel)
            0x15, 0x81,  //     Logical Minimum (-127)
            0x25, 0x7F,  //     Logical Maximum (+127)
            0x75, 0x08,  //     Report Size (8 bits)
            0x95, 0x01,  //     Report Count (1)
            0x81, 0x06,  //     Input (Data, Variable, Relative)

        0xC0,        //   End Collection (Physical)
    0xC0,            // End Collection (Application)
};
```

---

## Report Format (4 bytes sent every 10ms)

```
Byte 0:  [0][0][0][0][0][M][R][L]
          ↑padding        ↑Middle ↑Right ↑Left button

Byte 1:  X displacement  (int8_t, -127 to +127, positive = right)
Byte 2:  Y displacement  (int8_t, -127 to +127, positive = down)
Byte 3:  Scroll wheel    (int8_t, -127 to +127, positive = scroll down)
```

---

## Key Interview Points

- **Relative vs Absolute**: This descriptor uses `Relative` for X/Y — we send
  delta (change), not absolute position. That's why the cursor keeps moving
  while the board is tilted, and stops when it's flat.

- **USB polling interval**: Set to 10ms in the endpoint descriptor (100Hz).
  The host polls the device endpoint every 10ms and reads the latest report.

- **No driver needed**: Because we use standard HID Usage Pages (0x01 Generic
  Desktop, 0x09 Button), every modern OS knows how to interpret this without a
  custom driver — this is the power of HID standardization.

- **Report descriptor vs device descriptor**: The device descriptor identifies
  the USB class (HID). The report descriptor tells the host what the HID data
  means. Both are required for correct enumeration.
