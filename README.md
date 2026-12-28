<div align="center">

# 🏠 ESPHome LVGL Dashboard for Home Assistant

**A fast, good-looking touchscreen panel for the Guition JC3248W535 (ESP32-S3, 3.5″).**<br>
Lights, climate, energy, air alerts and a bedside clock. Pure ESPHome YAML, no cloud.

![ESPHome](https://img.shields.io/badge/ESPHome-2026.8-000000?logo=esphome&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home%20Assistant-ready-18BCF2?logo=homeassistant&logoColor=white)
![ESP32-S3](https://img.shields.io/badge/ESP32--S3-ESP--IDF-E7352C?logo=espressif&logoColor=white)
![LVGL](https://img.shields.io/badge/LVGL-9.5-F3C677)

<img src="images/ui-demo.jpg" alt="The dashboard on the device" width="420">

[Screens](#-screens) · [Get started](#-get-started) · [Make it yours](#-make-it-yours) · [How it stays fast](#-how-it-stays-fast) · [Troubleshooting](#-troubleshooting)

</div>

---

## ✨ Why it's nice

- 👆 **One tap to anything.** Four tabs, and every light in the apartment on a single screen.
- ⚡ **No lag.** A custom display driver redraws only what changed.
- 🎨 **Tiles tell the truth.** A lit lamp fills its tile, and an RGB lamp fills it with its own colour.
- 🚨 **Wakes up when it matters.** An air alert lights the screen and opens itself.
- 🌙 **Knows when to disappear.** Idle clock by day, dark at night.
- 🧩 **One line per device.** Tile, Home Assistant binding and commands included.

## 📱 Screens

| Tab | What you get |
|---|---|
| 🏠 **Home** | Clock, air alert status, outdoor weather, lights that are on, power and battery, temperature in every room |
| 💡 **Rooms** | Every light and fan by room, with temperature and humidity |
| 🌡️ **Climate** | Underfloor heating and ACs, target adjustable right in the list |
| ⚡ **Energy** | Current source and for how long, battery charge, time to full or empty, grid and battery figures |

```mermaid
flowchart LR
    Home(🏠 Home) --> Alerts(🚨 Air alerts)
    Home --> Settings(⚙️ Settings)
    Rooms(💡 Rooms) -- hold an RGB lamp --> Lamp(🎨 Brightness and colour)
    Climate(🌡️ Climate) -- tap a card --> Dial(🎛️ Dial, mode, fan)
    Energy(⚡ Energy)
```

**Gestures worth knowing**

| Do this | And this happens |
|---|---|
| Tap a tile in Rooms | Toggles it |
| Hold a tile marked `•••` | Opens brightness and colour |
| Hold the **Home** tab | Turns the screen off |
| Touch a dark screen or the clock | Only wakes the panel, never presses anything |

### 🌙 When nobody is around

**Settings → When idle** decides what happens after 30 s, 1, 5 or 10 minutes:

| Mode | Behaviour |
|---|---|
| **Stay on** | Nothing changes |
| **Clock** | A dim clock with date and outdoor temperature that glides to a new spot every minute. With **Night mode** it goes dark from 00:00 to 09:00 and comes back in the morning |
| **Turn off** *(default, 1 min)* | The screen goes dark |

With **Stay on during air alerts** enabled, an alert overrides all three.

---

## 🛒 Hardware

| | |
|---|---|
| **Board** | [Guition JC3248W535C](https://a.aliexpress.com/_EIyWvhw) |
| **Chip** | ESP32-S3, 16 MB flash, 8 MB octal PSRAM |
| **Screen** | 3.5″ IPS, 320 × 480, capacitive touch (AXS15231, QSPI) |
| **Case** | [3D-printed desktop enclosure](https://makerworld.com/en/models/1026987-guition-jc3248w535-3-5-esp32-desktop-enclosure?from=search#profileId-1009332) |

<details>
<summary>📌 Pinout</summary>

| Function | GPIO |
|---|---|
| Display CS | 45 |
| Display CLK | 47 |
| Display data | 21, 48, 40, 39 |
| Backlight PWM | 1 |
| Touch SDA | 4 |
| Touch SCL | 8 |

</details>

---

## 🚀 Get started

You need Home Assistant, Python 3.12–3.14 and a USB-C cable for the first flash.

**1. Install ESPHome**

```bash
python -m venv venv
source venv/bin/activate      # Windows: .\venv\Scripts\Activate.ps1
pip install esphome
```

**2. Create `secrets.yaml`** next to `index.yaml`

```yaml
wifi_ssid: "your-wifi"
wifi_password: "your-password"
api_encryption_key: "your-key"
```

Generate the key with:

```bash
python -c "import secrets, base64; print(base64.b64encode(secrets.token_bytes(32)).decode())"
```

**3. Put in your own entities**, see [Make it yours](#-make-it-yours).

**4. Flash it**

```bash
esphome run index.yaml                                      # first time, over USB
esphome run index.yaml --device esphome-web-e90dec.local    # later, over Wi-Fi
```

**5. Let it press buttons.** Add the device in Home Assistant, then open **Settings → Devices & services → ESPHome**, the device's ⚙️ options, and enable **Allow the device to perform Home Assistant actions**.

> [!IMPORTANT]
> Without step 5 the panel shows everything but controls nothing.

> [!WARNING]
> On Windows, build from **PowerShell**. Under Git Bash ESPHome can report success without producing any firmware.

---

## 🧩 Make it yours

### Lights, rooms and climate

It all lives in [`layouts/devices/index.yaml`](layouts/devices/index.yaml), one line per device:

```yaml
desk: !include { file: switch.yaml, vars: { uid: desk, entity: switch.desk, name: Desk, icon: "\U000F0335", on_color: "${color_on}", row: 3, x: 215, w: 93 } }
```

- `row` is the room, 0–3 from the top. A row fits three tiles (`x` 12 / 113 / 215, `w` 93) or two (`x` 12 / 165, `w` 143).
- For an RGB lamp use `rgb_light.yaml`, without `icon` and `on_color`.
- A new icon also has to be listed in [`layouts/fonts/fonts.yaml`](layouts/fonts/fonts.yaml).
- To count a lamp in **Lights** on Home, add `<uid>_state` to `count_lights` in [`layouts/scripts.yaml`](layouts/scripts.yaml).
- Climate entities are also listed in `climate_entities` in [`index.yaml`](index.yaml), in the same order.

### Sensors

<details>
<summary>📊 What the panel expects from Home Assistant</summary>

| Data | Entity | Values |
|---|---|---|
| **Outdoor** · [`outdoor.yaml`](layouts/data/outdoor.yaml) | `sensor.outdoor_temperature_temperature` | °C |
| | `sensor.outdoor_temperature_humidity` | % |
| **Air alerts** · [`air_alerts.yaml`](layouts/data/air_alerts.yaml) | `binary_sensor.m_kiiv_air` | `on` while an alert is active |
| | `sensor.m_kiiv` | `safe` / `yellow` / `red` |
| | `sensor.m_kiiv_air_alert_today_count_yellow`, `…_red` | number |
| **Energy** · [`energy.yaml`](layouts/data/energy.yaml) | `sensor.apartment_power_input_phase_a_power` | kW |
| | `sensor.apartment_power_input_phase_a_voltage` | V |
| | `sensor.40517480283_battery_soc` | % |
| | `sensor.40517480283_battery_voltage` | V |
| | `sensor.40517480283_battery_power` | W, negative while discharging |
| | `sensor.battery_energy_remaining_2` | Wh |
| | `sensor.battery_time_dynamic_2` | time as text, attribute `status`: `Charging` / `Discharging` / `Standby` |
| | `sensor.pv1800_work_state_duration` | attributes `current_state` (`bypass` = grid, `offgrid` = battery) and `duration_human` |

Rooms use `<sensor>_temperature` and `<sensor>_humidity`, where `<sensor>` is set per room in `layouts/devices/index.yaml`.

</details>

### Look and feel

| Change | Where |
|---|---|
| 🎨 Colours | [`layouts/tokens.yaml`](layouts/tokens.yaml) |
| 🔤 Fonts and icons | [`layouts/fonts/fonts.yaml`](layouts/fonts/fonts.yaml) |
| 🕐 Clock brightness, night hours | `saver_brightness`, `night_start`, `night_end` in [`index.yaml`](index.yaml) |

---

## ⚡ How it stays fast

This panel wants whole frames, and the usual workaround is to redraw the entire screen on every change. The bundled [`axs15231_frame`](components/axs15231_frame) driver avoids that:

```mermaid
flowchart LR
    A[Something changed] --> B[LVGL draws only that area]
    B --> C[Driver patches the frame in PSRAM]
    C --> D[Whole frame is sent from the other core]
```

Sliders also wait for your finger to settle before sending, so Home Assistant isn't flooded with every step of a drag.

---

## 🗂️ Project map

```
├── index.yaml            # Entry point and options
├── device.yaml           # Board, display, touch
├── common.yaml           # Wi-Fi, API, OTA
├── components/           # Display driver
└── layouts/
    ├── devices/          # ⭐ Your lights, rooms and climate
    ├── data/             # Energy, outdoor, alerts, clock, idle behaviour
    ├── pages/            # One file per screen
    ├── widgets/          # Reusable pieces
    ├── scripts.yaml      # Navigation, screen, commands
    ├── globals.yaml      # State and saved settings
    ├── tokens.yaml       # Colours
    ├── theme.yaml        # Default widget styles
    ├── ui.h              # C++ helpers
    └── dev.yaml          # Tools for UI work
```

<details>
<summary>🛠️ Working on the UI</summary>

In `index.yaml`, set `display_screenshot: "true"` and uncomment the `dev` package. You get:

- `http://<device>/screenshot`: the current frame as raw RGB565, 320 × 480, big-endian
- buttons on the device's web page that open any screen and simulate alerts, night, idling and battery power

Turn both off afterwards, since anyone on your network can use them.

</details>

---

## 🩹 Troubleshooting

| Symptom | Try this |
|---|---|
| Data shows, buttons do nothing | Step 5 of [Get started](#-get-started) |
| A value shows `--` | The entity is unavailable or has another name in Home Assistant |
| "Home Assistant unreachable" in Settings | Check the API key and that the device is added in Home Assistant |
| No Wi-Fi | Check `secrets.yaml`; the board supports 2.4 GHz only |
| The panel restarts by itself | Look at the **Reset Reason** sensor in Home Assistant. `power-on event` means it lost power: don't share its supply with an LED strip |
| One tap counts as several | Keep the touch `update_interval` at 50 ms and don't raise the I²C clock |
| Black screen | Touch it, it may just be asleep. Otherwise check the PSRAM mode (octal) and the pinout |

---

<div align="center">

Built with [ESPHome](https://esphome.io/) · [LVGL](https://lvgl.io/) · [Home Assistant](https://www.home-assistant.io/) · [Material Design Icons](https://pictogrammers.com/library/mdi/) · [Figtree](https://fonts.google.com/specimen/Figtree)

Open source: use it, change it, share it. ⭐ if it ended up on your wall.

</div>
