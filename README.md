# RP2040 USB Mouse Jiggler (Stealth)

A stealth USB mouse jiggler firmware for **RP2040-Zero** (and other RP2040 boards). It appears to the host as a **generic HID mouse** (or an impersonated known device) and periodically moves the cursor 1 pixel to prevent sleep / screensaver activation. No serial port, no MIDI, no mass‑storage drive, no LED — just a mouse.

## How it works

The device enumerates as a **USB HID mouse only** (no CDC‑ACM serial, no MIDI, no disk drive). It runs a repeating movement super‑cycle identical to the [ESP32 BLE Mouse Jiggler](https://github.com/jprats/esp32-bl-mousejiggler):

- **Box + diagonal pattern**, 16 moves total, zero net drift
- Each move is **1 pixel**, immediately undone by the opposite move
- Random delay between moves: **0–10 s jitter**
- After each move, **3 % chance** to pause **3–15 s**
- During idle pauses the device sends keepalive no‑ops to prevent HID timeout

The timing and randomness are **identical** to the ESP32 version so behaviour is consistent across platforms.

### Startup scramble

When first plugged in (with the host awake), the device runs a **visible scramble sequence** — fast, wide mouse movements (±100 px) that look like someone shaking the mouse to find the cursor. This confirms the device is working and may trigger macOS mouse‑enhancer / cursor‑locator apps.

After the scramble, it settles into the stealth jiggle.

### USB identity

By default the device presents as **Generic / USB Optical Mouse** (pid.codes VID `0x1209` / PID `0x0001`).  
You can **impersonate a known device** locally via `config.local.h` (see [USB identity](#usb-identity)).

## Hardware

- **Board:** RP2040-Zero (or any RP2040 board — Pico, Pico W, etc.)
- **Framework:** Arduino (Earle Philhower core) via PlatformIO
- **LED:** none — stays off for full stealth

## Project structure

```
├── src/
│   ├── config.h                Default neutral USB IDs (pid.codes)
│   ├── config.local.h          Local override — gitignored (see example)
│   ├── config.local.h.example  Template for impersonation
│   └── main.cpp                Stealth mouse jiggler — runtime USB override
├── .gitignore
├── platformio.ini
└── README.md
```

## Build & Flash

### Prerequisites

Install [PlatformIO](https://platformio.org/) (CLI or IDE extension).

### Build

```bash
pio run --environment rp2040zero
```

### Flash (UF2 copy — no serial upload needed)

1. **Enter boot mode:** hold the **BOOT** button, tap **RESET**, then release BOOT
2. A drive named `RPI-RP2` should appear
3. Copy the UF2 file:

   ```bash
   ditto .pio/build/rp2040zero/firmware.uf2 /Volumes/RPI-RP2/firmware.uf2
   ```

   (Using `ditto` avoids extended‑attribute issues that can prevent the copy from taking effect.)

4. The drive ejects automatically — the device reboots and runs the new firmware

### Flash for other RP2040 boards

Add a new `[env:your-board]` section to `platformio.ini` — copy the existing environment and change the `board` line.  
Most RP2040 variants work without code changes.

```bash
# List available boards
pio boards
```

## USB identity

The device advertises as **Generic / USB Optical Mouse** by default. To impersonate a known vendor product, create a **local‑only** override file:

1. Copy `src/config.local.h.example` to `src/config.local.h`
2. Set your desired VID, PID, manufacturer and product strings
3. Build as usual

**`config.local.h` is listed in `.gitignore` and will never be committed** — this avoids trademark issues if you publish the project publicly.

### How it works

`config.local.h` uses `#undef` / `#define` to override the compile‑time `-D` flags that the board definition injects.  
Then `config.h` sees the macros are already defined and skips its defaults.

At runtime, `main.cpp` calls:

```cpp
USB.setVIDPID(USB_VID, USB_PID);
USB.setManufacturer(USB_MANUFACTURER);
USB.setProduct(USB_PRODUCT);
```

…which overrides the TinyUSB device descriptor **after** the USB stack has initialised (the core's USB descriptor callbacks read these runtime values).

### Example — Logitech Wireless Receiver

```cpp
// config.local.h
#undef USB_VID
#define USB_VID 0x046D
#undef USB_PID
#define USB_PID 0xC542
#undef USB_MANUFACTURER
#define USB_MANUFACTURER "Logitech"
#undef USB_PRODUCT
#define USB_PRODUCT "Wireless Receiver"
```

### Default (neutral) values

```cpp
// config.h (fallback)
#define USB_VID          0x1209     // pid.codes vendor
#define USB_PID          0x0001     // pid.codes product
#define USB_MANUFACTURER "Generic"
#define USB_PRODUCT      "USB Optical Mouse"
```

## Stealth details

- **No serial port** — `-DDISABLE_USB_SERIAL` removes CDC‑ACM from the USB descriptor
- **No MIDI** — `-DDISABLE_USB_MIDI` removes MIDI interfaces
- **No mass‑storage drive** — the UF2 bootloader is only active when the user holds BOOT+RESET
- **No LED** — RGB LED stays off for full stealth
- **Watchdog disabled** — `watchdog_hw->ctrl = 0x0` in `setup()`
- **Device name looks like a normal mouse** — "Generic USB Optical Mouse" or whatever the local override specifies

### What the host sees

On macOS, `ioreg` shows only a single HID interface — no serial, no MIDI, no other composite‑device functions.

## Configuration

All tunable constants are in `src/config.h` (or overridden in `src/config.local.h`):

| Constant               | Default   | Description                        |
|------------------------|-----------|------------------------------------|
| `USB_VID`              | `0x1209`  | USB vendor ID (pid.codes)          |
| `USB_PID`              | `0x0001`  | USB product ID                     |
| `USB_MANUFACTURER`     | `"Generic"` | Manufacturer string              |
| `USB_PRODUCT`          | `"USB Optical Mouse"` | Product string          |
| `MOVE_DELAY_MAX`       | 10000 ms  | Max jitter delay between moves     |
| `IDLE_PAUSE_MIN`       | 3000 ms   | Minimum idle pause duration        |
| `IDLE_PAUSE_MAX`       | 15000 ms  | Maximum idle pause duration        |
| `IDLE_PAUSE_PCT`       | 3         | Percentage chance of an idle pause |
| `MOVES_PER_SUPER_CYCLE`| 16        | Moves per complete pattern cycle   |

The movement sequence itself is hardcoded in `main.cpp` (box + diagonal, same as the ESP32 version).

## Dependencies

- **Earle Philhower core** — built‑in `Mouse` and `USB` classes
- **No external libraries** — the PIO WS2812 driver was removed; no LED dependencies

## License

MIT
