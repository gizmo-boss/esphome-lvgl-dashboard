# 🏠 ESPHome Home Assistant Display

A beautiful, touch-enabled smart home control panel built with ESPHome and LVGL for the JC3248W535C ESP32-S3 display module. Control your lights, climate, and monitor energy usage directly from a sleek wall-mounted touchscreen.

<p align="center">
  <img src="images/ui-demo.jpg" alt="UI Demo" width="400">
</p>

---

## 📟 Device Specifications

| Specification | Details |
|---------------|---------|
| **Model** | JC3248W535C_I |
| **MCU** | ESP32-S3 (Dual-core, 240MHz) |
| **Display** | 3.5" IPS Capacitive Touch LCD |
| **Resolution** | 320 × 480 pixels |
| **PSRAM** | 8MB (Octal mode) |
| **Flash** | 16MB |
| **Touch Controller** | AXS15231 |
| **Display Interface** | QSPI |
| **Framework** | ESP-IDF |

### 🛒 Where to Buy

- **Display Module**: [AliExpress — Guition JC3248W535C](https://a.aliexpress.com/_EIyWvhw)

### 🖨️ 3D Printed Case

- **Desktop Enclosure**: [MakerWorld — Guition JC3248W535 3.5" ESP32 Desktop Enclosure](https://makerworld.com/en/models/1026987-guition-jc3248w535-3-5-esp32-desktop-enclosure?from=search#profileId-1009332)

---

## ✨ Features

Four tabs, and everything else one tap from them:

- **Home** — clock, air alert status, outdoor weather, lights that are on, battery and grid power, temperature in every room. Every block opens its details.
- **Rooms** — every light and fan on one screen, grouped by room with temperature and humidity. Tap to toggle; hold an RGB lamp for its brightness and colour.
- **Climate** — underfloor heating and ACs, target adjustable right in the list. Tap a card for the dial, modes and fan speed.
- **Energy** — current source (grid or battery) and for how long, battery charge, time to full/empty, grid and battery figures.

Also:

- **Air alerts** — live level (yellow / red), duration and today's counts of each; opens by itself and keeps the screen on during an alert (optional).
- **Settings** — screen brightness, auto screen-off (60 s), alert behaviour, connection status.
- **Screen off** — from Settings or by holding the Home tab. The touch that wakes the screen never presses anything.

---

## 📋 Prerequisites

- **Python 3.11** (Python 3.14 not yet supported by ESPHome)
- **Home Assistant** instance running on your network
- **ESPHome** integration enabled in Home Assistant
- **USB-C cable** for initial flashing

---

## 🚀 Setup

### Windows

```powershell
# Create virtual environment with Python 3.11
py -3.11 -m venv venv

# Activate virtual environment
.\venv\Scripts\Activate.ps1

# Install ESPHome
pip install esphome
```

### macOS / Linux

```bash
# Create virtual environment
python3.11 -m venv venv

# Activate virtual environment
source venv/bin/activate

# Install ESPHome
pip install esphome
```

---

## ⚙️ Configuration

### 1. Create `secrets.yaml`

Copy and customize your secrets file:

```yaml
# WiFi Configuration
wifi_ssid: "your-wifi-ssid"
wifi_password: "your-wifi-password"

# Home Assistant
ha_ip: "http://homeassistant.local:8123"
api_encryption_key: "your-api-encryption-key"

```

### 2. Generate API Encryption Key

Generate a secure key using:

```bash
python -c "import secrets, base64; print(base64.b64encode(secrets.token_bytes(32)).decode())"
```

### 3. Customize Entity IDs

- Lights, rooms and climate devices: `layouts/devices/index.yaml` (climate entities also in `index.yaml`, `climate_entities`)
- Energy, weather, air alerts: `layouts/data/`

---

## 🔧 Compile & Upload

### Via USB (First Time)

```powershell
# Activate venv first
.\venv\Scripts\Activate.ps1

# Compile and upload via USB
esphome run index.yaml
```

### Via Web Dashboard

```powershell
# Start the ESPHome dashboard
esphome dashboard .
```

Then open `http://localhost:6052` in your browser.

### Over-the-Air (OTA)

After initial USB flash, updates can be pushed wirelessly:

```powershell
esphome run index.yaml --device esphome-web-e90dec.local
```

---

## 📁 Project Structure

```
HomeAssistant_Display/
├── index.yaml              # Main entry point
├── device.yaml             # Hardware configuration (ESP32-S3, display, touch)
├── common.yaml             # WiFi, API, sensors, OTA config
├── secrets.yaml            # Credentials (not committed to git)
├── components/
│   └── axs15231_frame/     # Display driver: partial rendering, whole-frame transfer
│
└── layouts/
    ├── main.yaml           # LVGL setup: navbar, page list, packages
    ├── devices/
    │   ├── index.yaml      # ← every device on the panel, one line each
    │   └── *.yaml          # Templates: switch, rgb_light, room, climate
    ├── pages/              # One file per screen
    ├── widgets/            # Reusable pieces (card, stat, buttons)
    ├── data/               # Other Home Assistant data: energy, outdoor, alerts, clock
    ├── scripts.yaml        # Navigation, screen, lamp and climate commands
    ├── globals.yaml
    ├── tokens.yaml         # Colours
    ├── theme.yaml          # Default widget styles
    ├── ui.h                # C++ helpers for lambdas
    ├── fonts/
    └── dev.yaml            # Page buttons for UI work, off by default
```

---

## 🎯 Adding New Devices

Add one line to `layouts/devices/index.yaml`. It creates the tile, the Home Assistant binding and the commands:

```yaml
my_lamp: !include { file: switch.yaml, vars: { uid: my_lamp, entity: switch.my_lamp, name: Desk, icon: "\U000F0335", on_color: "${color_on}", row: 3, x: 215, w: 93 } }
```

`row` is the room (0–3 from the top); `x`/`w` place the tile in it. For an RGB lamp use `rgb_light.yaml` (no `icon`/`on_color`). Add `my_lamp_state` to `count_lights` in `layouts/scripts.yaml` to include it in the Lights count on Home.

### Working on the UI

In `index.yaml`, set `display_screenshot: "true"` and uncomment the `dev` package. `http://<device>/screenshot` then returns the current frame (raw RGB565, 320×480, big-endian), and the device's web page gets buttons that open each screen. Turn both off afterwards.

On Windows, build from PowerShell: under Git Bash ESPHome reports success without producing firmware.

---

## 🔌 Pin Configuration

| Function | GPIO |
|----------|------|
| Display CS | 45 |
| Display CLK | 47 |
| Display Data | 21, 48, 40, 39 |
| Backlight PWM | 1 |
| I2C SDA (Touch) | 4 |
| I2C SCL (Touch) | 8 |

---

## 🐛 Troubleshooting

### Display Not Working
- Verify PSRAM is in octal mode at 80MHz
- Check SPI pins match your hardware revision

### Touch Not Responding
- Confirm I2C address `0x3B` for AXS15231
- Check SDA/SCL wiring

### WiFi Connection Issues
- Verify `secrets.yaml` credentials
- Check 2.4GHz network availability (5GHz not supported)

### Home Assistant Not Connecting
- Ensure API encryption key matches HA integration
- Verify HA is on the same network segment

---

## 📄 License

This project is open source. Feel free to use, modify, and distribute.

---

## 🙏 Acknowledgments

- [ESPHome](https://esphome.io/) — The foundation for this project
- [LVGL](https://lvgl.io/) — Powerful graphics library
- [Material Design Icons](https://materialdesignicons.com/) — Beautiful icon set
- [Home Assistant](https://www.home-assistant.io/) — Smart home platform
