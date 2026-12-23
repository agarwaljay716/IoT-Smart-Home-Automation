<div align="center">

# 🏠 IoT Smart Home Automation

**An ESP32-based local WiFi home automation system with sensor-driven fan and water pump control, OLED telemetry, physical buttons, and a responsive web dashboard.**

---

</div>

## Project Title and Short Description

**IoT Smart Home Automation** is a single-board ESP32 firmware project (`Code.ino`) that controls lighting, a fan, and a water pump through a 4-channel relay module. It combines DHT22 temperature/humidity sensing and HC-SR04 ultrasonic distance sensing with hysteresis-based automatic control, while offering manual override through a browser dashboard or physical push buttons. Everything runs locally on an ESP32 WiFi access point — no router, cloud service, or internet connection is required.

## Badges

<div align="center">

<img src="https://img.shields.io/badge/ESP32-Smart%20Home-000000?logo=espressif&logoColor=white" alt="ESP32">
<img src="https://img.shields.io/badge/Arduino-IDE-00979D?logo=arduino&logoColor=white" alt="Arduino">
<img src="https://img.shields.io/badge/IoT-Home%20Automation-0284C7" alt="IoT">
<img src="https://img.shields.io/badge/License-MIT-yellow.svg" alt="License: MIT">

</div>

---

## About the Project

This project was built as a practical, self-contained home automation controller. The ESP32 hosts a lightweight HTTP web server and a mobile-friendly dashboard while continuously polling sensors and updating a local OLED display.

Design goals reflected in the implementation:

- **Local-first operation** — the ESP32 creates its own WiFi access point; the dashboard is reachable at `http://192.168.4.1` (printed as `WiFi.softAPIP()` on the Serial Monitor).
- **Non-blocking scheduling** — sensor reads, OLED refreshes, and button debouncing are timed with `millis()` rather than blocking `delay()`.
- **Hysteresis-based automation** — separate ON/OFF thresholds prevent rapid relay chatter when readings hover near a setpoint.
- **Manual override priority** — browser commands and physical buttons always take precedence over automatic control; automatic mode is restored explicitly.
- **Graceful degradation** — if the OLED is missing or the DHT22 returns invalid data, the sketch keeps running and reports the fault on the display/Serial Monitor.

> [!NOTE]
> All behaviors above are derived directly from `Code.ino`. Features such as cloud telemetry, MQTT, OTA updates, authentication, and persistent configuration are **not** implemented.

## Key Features

- 🌐 **Local web dashboard** served from an ESP32 WiFi access point; live status refreshes every 2 seconds
- 🔌 **4-channel active-low relay control** — light, fan, water pump, and one spare channel (reserved, initialized OFF)
- 🌡️ **DHT22 environment sensing** with automatic fan control using temperature and humidity hysteresis
- 📏 **HC-SR04 ultrasonic distance sensing** with automatic water pump control using distance hysteresis
- 🖥️ **SSD1306 128x64 OLED** local status screen over I2C (address `0x3C`)
- 🔘 **Two debounced physical push buttons** (50 ms debounce) for manual light and fan control
- 🔄 **Manual / automatic modes** with manual priority and explicit auto-mode restore endpoints
- 📊 **JSON status endpoint** (`/status`) for integrating with other tools
- 💾 **Flash-resident dashboard HTML** (`PROGMEM` + `send_P`) to avoid heap fragmentation

---

## Hardware Components

| # | Component | Qty | Specification / Notes |
| --- | --- | --- | --- |
| 1 | 🧠 ESP32 development board | 1 | ESP32-WROOM-32 (e.g. DevKit V1, 30-pin), USB-C or Micro-USB |
| 2 | 🔌 4-channel relay module | 1 | 3.3 V-compatible trigger, **active-low** (`LOW` = ON, `HIGH` = OFF), optocoupler isolation recommended |
| 3 | 🌡️ DHT22 / AM2302 temperature & humidity sensor | 1 | Single-bus digital, 3.3–5 V; bare sensor needs a 4.7 kΩ pull-up on DATA |
| 4 | 📏 HC-SR04 ultrasonic distance sensor | 1 | 5 V VCC, Trig/Echo; **Echo is 5 V → level-shift to 3.3 V for ESP32** |
| 5 | 🖥️ SSD1306 OLED display module | 1 | 128x64 px, I2C, address `0x3C`, 4-pin (GND, VCC, SCL, SDA) |
| 6 | 🔘 Momentary push button | 2 | Normally open (NO), tactile 6x6 mm or similar |
| 7 | 🔋 External power supply for loads | 1 | Rated for the light / fan / pump (e.g. 5 V or 12 V DC, sufficient current) |
| 8 | 🔌 Relay load devices | 3 | 💡 Light (lamp), 🌀 Fan (DC or AC), 💧 Water pump (submersible/DC) |
| 9 | 🧵 Jumper wires | ~20 | Male-to-male, male-to-female, Dupont |
| 10 | 🍞 Breadboard or perfboard + enclosure | 1 | Optional but recommended for a permanent build |
| 11 | ⚡ Resistors for Echo level divider | 2 | 1 kΩ + 2 kΩ (or 4.7 kΩ + 10 kΩ) — see wiring section |
| 12 | 🔌 USB cable + PC | 1 | For uploading the sketch and Serial Monitor |
| 13 | 🛡️ Fuse / circuit breaker | 1 | Optional, sized for the load circuit (recommended for mains AC) |

## Software and Technologies Used

| Category | Technology / Library | Source |
| --- | --- | --- |
| Language | Arduino C++ (`.ino`) | `Code.ino` |
| IDE | Arduino IDE (2.x recommended) or `arduino-cli` | — |
| Board platform | `esp32` by Espressif Systems | Boards Manager |
| WiFi / AP | `WiFi.h` (bundled with ESP32 core) | ESP32 core |
| HTTP server | `WebServer.h`, port 80 (bundled with ESP32 core) | ESP32 core |
| I2C bus | `Wire.h` (bundled with ESP32 core) | ESP32 core |
| DHT22 driver | `DHT` (Adafruit DHT sensor library) | Library Manager |
| OLED graphics | `Adafruit GFX Library` | Library Manager |
| OLED driver | `Adafruit SSD1306` | Library Manager |
| Dashboard | Embedded HTML / CSS / JavaScript (`fetch`, `setInterval`) | `DASHBOARD_HTML` in `Code.ino` |
| Protocols | WiFi 802.11 b/g/n (AP mode), HTTP GET, I2C | — |

---

## Circuit Connections and GPIO Pin Mapping

### ESP32 GPIO Assignment

| ESP32 GPIO | Connected To | Function / Notes |
| --- | --- | --- |
| `GPIO 26` | 🔌 Relay IN1 — 💡 Light | Active-low relay trigger (`LOW` = ON) |
| `GPIO 27` | 🔌 Relay IN2 — 🌀 Fan | Active-low relay trigger (`LOW` = ON) |
| `GPIO 25` | 🔌 Relay IN3 — 💧 Pump | Active-low relay trigger (`LOW` = ON) |
| `GPIO 33` | 🔌 Relay IN4 — ⚪ Spare | Initialized OFF, unused in control logic |
| `GPIO 4` | 🌡️ DHT22 DATA | Digital input; 4.7 kΩ pull-up to 3.3 V if module lacks one |
| `GPIO 32` | 🔘 Light button | One side to GPIO, other side to **GND** (`INPUT_PULLUP`) |
| `GPIO 13` | 🔘 Fan button | One side to GPIO, other side to **GND** (`INPUT_PULLUP`) |
| `GPIO 23` | 📏 HC-SR04 TRIG | Output trigger pulse |
| `GPIO 19` | 📏 HC-SR04 ECHO | Input via 3.3 V level divider (see below) |
| `GPIO 21` | 🖥️ OLED SDA | I2C data |
| `GPIO 22` | 🖥️ OLED SCL | I2C clock |
| `3V3` | OLED VCC, DHT22 VCC (3.3 V modules) | 3.3 V rail |
| `5V` (VIN) | HC-SR04 VCC, relay module VCC (5 V coil) | When powered via USB/VIN |
| `GND` | Common ground for all modules | Must be shared with the external supply |

### Relay Output Side (Loads)

Each relay channel provides `COM`, `NO` (normally open), and `NC` (normally closed) terminals. The firmware uses `COM` → `NO` (closed when energized):

| Channel | Control GPIO | Load Wiring |
| --- | --- | --- |
| 💡 IN1 — Light | GPIO 26 | External supply `+` → `COM`, `NO` → Light `+`, Light `−` → Supply `−` |
| 🌀 IN2 — Fan | GPIO 27 | External supply `+` → `COM`, `NO` → Fan `+`, Fan `−` → Supply `−` |
| 💧 IN3 — Pump | GPIO 25 | External supply `+` → `COM`, `NO` → Pump `+`, Pump `−` → Supply `−` |
| ⚪ IN4 — Spare | GPIO 33 | Unconnected (reserved for future use) |

All four relays are driven OFF (`HIGH`) at startup, after `pinMode(..., OUTPUT)` is configured.

### HC-SR04 Echo Level Divider

The HC-SR04 Echo pin outputs ~5 V, which exceeds the ESP32's 3.3 V input limit. Use a resistor divider:

```mermaid
flowchart LR
    E["📏 HC-SR04 ECHO<br/>~5 V"] -->|"1 kΩ"| M["📍 Junction"]
    M -->|"2 kΩ"| G["⏚ GND"]
    M -->|"~3.3 V"| P["🧠 ESP32 GPIO 19"]
```

### Full Wiring Diagram

```mermaid
flowchart TB
    subgraph PSU["🔋 External Load Supply"]
        EXT["+ / −"]
    end

    subgraph ESP["🧠 ESP32"]
        P["3V3 | 5V/VIN | GND"]
        G["GPIO 26, 27, 25, 33"]
        D["GPIO 4"]
        B["GPIO 32, 13"]
        U["GPIO 23, 19"]
        I["GPIO 21, 22"]
    end

    subgraph REL["🔌 4-Channel Relay (active-low)"]
        IN["IN1..IN4 + VCC + GND"]
        OUT["COM / NO × 4"]
    end

    subgraph LOADS["⚡ Loads"]
        L["💡 Light"]
        F["🌀 Fan"]
        PMP["💧 Water Pump"]
    end

    subgraph LOWV["📥 Low-Voltage Peripherals"]
        DHT["🌡️ DHT22"]
        BTNS["🔘 2× Push Buttons"]
        SR["📏 HC-SR04 + Echo Divider"]
        OLED["🖥️ SSD1306 OLED"]
    end

    P <-->|"common GND + power"| LOWV
    P <--> REL
    G --> IN
    IN -->|"VCC / GND"| P
    EXT --> OUT
    OUT --> L & F & PMP
    L & F & PMP --> EXT
    D <-->|"DATA + 4.7 kΩ pull-up"| DHT
    B <-->|"to GND"| BTNS
    U <-->|"TRIG / ECHO"| SR
    I <-->|"I2C SDA / SCL"| OLED
```

---

## System Architecture

The ESP32 sits between local inputs (sensors, buttons, browser) and the relay outputs, running an HTTP server and a millis-based scheduler in a single loop.

```mermaid
flowchart LR
    subgraph Inputs["📥 Inputs"]
        DHT["🌡️ DHT22<br/>Temp + Humidity"]
        US["📏 HC-SR04<br/>Distance"]
        BTN["🔘 Push Buttons<br/>Light + Fan"]
        WEB["📱 Web Browser<br/>HTTP Commands"]
    end

    ESP["🧠 ESP32<br/>WiFi AP + WebServer"]

    subgraph Outputs["📤 Outputs"]
        RELAY["🔌 4-Channel Relay<br/>💡 Light | 🌀 Fan | 💧 Pump | ⚪ Spare"]
        OLED["🖥️ OLED 128x64<br/>Local Status"]
        JSON["📊 /status<br/>Live JSON"]
        SERIAL["🖨️ Serial Monitor<br/>115200 baud"]
    end

    DHT -->|GPIO 4| ESP
    US -->|GPIO 23 / 19| ESP
    BTN -->|GPIO 32 / 13| ESP
    WEB <-->|WiFi AP| ESP
    ESP -->|GPIO 26 / 27 / 25 / 33| RELAY
    ESP -->|I2C GPIO 21 / 22| OLED
    ESP --> JSON
    ESP --> SERIAL
```

## How the System Works

`setup()` configures pins, initializes sensors and OLED, starts the WiFi access point and web server, and defaults the pump to OFF in AUTO mode. `loop()` then repeats the following non-blocking schedule:

```mermaid
flowchart TD
    START([⚡ setup: relays OFF, buttons, sensors, OLED, WiFi AP, WebServer]) --> LOOP([🔄 loop])

    LOOP --> A["🌐 server.handleClient()"]
    A --> B["🔘 checkButtons()<br/>50 ms debounce"]
    B --> C{"⏱️ 2500 ms since<br/>last DHT read?"}
    C -->|Yes| D["🌡️ updateDHT()<br/>fan AUTO logic"]
    C -->|No| E
    D --> E{"⏱️ 300 ms since<br/>last ultrasonic read?"}
    E -->|Yes| F["📏 updateUltrasonic()<br/>pump AUTO logic"]
    E -->|No| G
    F --> G{"⏱️ 1000 ms since<br/>last OLED update?"}
    G -->|Yes| H["🖥️ updateOLED()"]
    G -->|No| LOOP
    H --> LOOP
```

| Task | Function | Interval |
| --- | --- | --- |
| HTTP requests | `server.handleClient()` | Every loop cycle |
| Button debounce | `checkButtons()` | Every loop cycle (50 ms stability) |
| DHT22 read + fan auto | `updateDHT()` | 2500 ms |
| HC-SR04 read + pump auto | `updateUltrasonic()` | 300 ms |
| OLED refresh | `updateOLED()` | 1000 ms |
| Dashboard polling | `updateDashboard()` (browser) | 2000 ms |

Distance is computed from the echo pulse width as `duration * 0.0343 / 2.0` cm and accepted only when `0 < distance <= 400 cm`; invalid readings clear `ultrasonicValid` and throttle the `"Ultrasonic Sensor Error"` Serial message to once every 2 seconds.

## Operating Modes (Manual and Automatic)

Manual control always has priority. Web commands (`/fan/on`, `/fan/off`, `/pump/on`, `/pump/off`) and the physical fan button switch the affected device to MANUAL; `/fan/auto` and `/pump/auto` restore AUTO. The light is manual-only.

### 🌀 Fan — Automatic Logic (AUTO by default)

| Condition | Action |
| --- | --- |
| `temperature >= 30.0 °C` **or** `humidity >= 70.0 %` | Fan **ON** |
| `temperature <= 28.0 °C` **and** `humidity <= 65.0 %` | Fan **OFF** |
| Between thresholds | Hold previous state (hysteresis) |
| Invalid DHT22 reading (`NAN`) | `dhtValid = false`; in AUTO, fan **OFF** (fail-safe) |

```mermaid
flowchart TD
    S["🌡️ Read DHT22"] --> V{"✅ Valid reading?"}
    V -->|No| ERR["⚠️ dhtValid = false<br/>if AUTO → 🌀 Fan OFF"]
    V -->|Yes| M{"🔄 fanAutoMode?"}
    M -->|No| MAN["🎛️ Hold manual state"]
    M -->|Yes| Q{"🔥 temp >= 30 °C<br/>OR 💧 humidity >= 70 %?"}
    Q -->|Yes| ON["🌀 Fan ON"]
    Q -->|No| R{"❄️ temp <= 28 °C<br/>AND humidity <= 65 %?"}
    R -->|Yes| OFF["🌀 Fan OFF"]
    R -->|No| HOLD["➖ Maintain previous state"]
```

### 💧 Water Pump — Automatic Logic (AUTO by default)

The HC-SR04 points down toward the water surface: a larger distance means a lower water level.

| Condition | Action |
| --- | --- |
| `distance > 10.0 cm` | Pump **ON** |
| `distance <= 3.0 cm` | Pump **OFF** |
| `3.0 cm < distance <= 10.0 cm` | Hold previous state (hysteresis) |

```mermaid
flowchart TD
    S["📏 Trigger HC-SR04<br/>pulseIn echo"] --> V{"✅ 0 < distance <= 400 cm?"}
    V -->|No| ERR["⚠️ ultrasonicValid = false"]
    V -->|Yes| M{"🔄 pumpAutoMode?"}
    M -->|No| MAN["🎛️ Hold manual state"]
    M -->|Yes| Q{"🌊 distance > 10 cm?"}
    Q -->|Yes| ON["💧 Pump ON"]
    Q -->|No| R{"🛑 distance <= 3 cm?"}
    R -->|Yes| OFF["💧 Pump OFF"]
    R -->|No| HOLD["➖ Maintain previous state"]
```

> [!IMPORTANT]
> When the ultrasonic reading is invalid, `pumpAutoMode` remains enabled and the pump holds its **last** state — it does not automatically turn OFF. For unattended water tanks, add an external fail-safe (float switch or independent cutoff). The fan button switches to MANUAL with no physical button to return to AUTO; use `/fan/auto` from the dashboard.

## Web Dashboard Overview

The dashboard is generated from `DASHBOARD_HTML` (stored in flash via `PROGMEM`) and served at `/` over the ESP32 access point. It provides control cards for lighting, fan, water pump, environment monitoring, and system status, with dark-themed responsive CSS and 2-second live updates.

```mermaid
sequenceDiagram
    participant U as 📱 User
    participant E as 🧠 ESP32
    participant R as 🔌 Relays
    participant S as 📡 Sensors

    U->>E: Connect to WiFi AP
    U->>E: GET /
    E-->>U: 🖥️ Dashboard HTML
    loop Every 2 seconds
        U->>E: GET /status
        E->>S: Read cached DHT22 / HC-SR04
        E-->>U: 📊 JSON status
    end
    U->>E: GET /light/on (or /fan, /pump)
    E->>R: ⚡ Switch relay
    E-->>U: 200 OK
```

### HTTP Endpoints

| Endpoint | Action |
| --- | --- |
| `GET /` | 🖥️ Web dashboard HTML |
| `GET /status` | 📊 Live JSON status (`light`, `fan`, `pump`, `auto`, `pumpAuto`, `ultrasonicValid`, `distance`, `dhtValid`, `temp`, `humidity`) |
| `GET /light/on`, `/light/off`, `/light/toggle` | 💡 Control light relay |
| `GET /fan/on`, `/fan/off`, `/fan/auto` | 🌀 Control fan (manual or auto) |
| `GET /pump/on`, `/pump/off`, `/pump/auto` | 💧 Control pump (manual or auto) |

### OLED Display

Updates every 1000 ms when a SSD1306 at address `0x3C` is detected, showing temperature, humidity, light state, fan state + mode, and pump state + mode. If initialization fails, the sketch continues and logs `"OLED initialization failed"` to Serial at 115200 baud.

---

## Installation and Setup Guide

### Step 1️⃣ — Install Software

1. 💻 Download and install the **Arduino IDE** (2.x recommended) from arduino.cc.
2. 📦 Open **Tools → Board → Boards Manager**, search for `esp32`, and install **esp32 by Espressif Systems**.
3. 📚 Open **Tools → Manage Libraries** and install:
   - `DHT sensor library` by Adafruit (install its dependency `Adafruit Unified Sensor` when prompted)
   - `Adafruit GFX Library`
   - `Adafruit SSD1306`
4. 🔌 Connect the ESP32 to your PC with a USB cable and select **Tools → Board → ESP32 Dev Module** and the correct **Port**.

### Step 2️⃣ — Breadboard the Low-Voltage Circuit (Power Off!)

1. ⏚ Connect all `GND` pins together: ESP32 GND, relay module GND, DHT22 GND, HC-SR04 GND, OLED GND, both buttons, and the external supply negative.
2. 🖥️ Wire the OLED: `VCC → 3V3`, `GND → GND`, `SDA → GPIO 21`, `SCL → GPIO 22`.
3. 🌡️ Wire the DHT22: `VCC → 3V3`, `GND → GND`, `DATA → GPIO 4`. Add a 4.7 kΩ resistor between DATA and 3V3 if your breakout does not already include one.
4. 📏 Wire the HC-SR04: `VCC → 5V`, `GND → GND`, `TRIG → GPIO 23`, and `ECHO → 1 kΩ → GPIO 19` with `2 kΩ` from GPIO 19 to GND.
5. 🔘 Wire each push button between its GPIO (`32` light, `13` fan) and GND. No external resistor is needed (`INPUT_PULLUP`).
6. 🔌 Wire the relay inputs: `IN1 → GPIO 26`, `IN2 → GPIO 27`, `IN3 → GPIO 25`, `IN4 → GPIO 33`, plus relay `VCC`/`GND` as required by your module.

### Step 3️⃣ — Wire the Loads (Power Off!)

1. ⚠️ Disconnect all power before wiring loads.
2. For each of the three loads, run the external supply positive to the relay `COM`, `NO` to the load positive, and load negative back to the supply negative.
3. Leave channel 4 (`IN4` / spare) unconnected.
4. 🔎 Double-check for shorts, bare wires, and that load voltage/current stays within relay ratings.

### Step 4️⃣ — Configure Wi-Fi and Upload

1. 📂 Open `Code.ino` in Arduino IDE.
2. 🔐 Replace the `ssid` and `password` placeholders near the top of `Code.ino` with your own network name and an 8+ character password:
   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```
3. ⚙️ Optionally adjust thresholds (`TEMP_ON`, `TEMP_OFF`, `HUM_ON`, `HUM_OFF`, `PUMP_ON_DISTANCE`, `PUMP_OFF_DISTANCE`) and pin defines.
4. ⬆️ Click **Verify**, then **Upload** (hold `BOOT` on the ESP32 if upload fails to enter bootloader mode).
5. 🖨️ Open **Serial Monitor** at **115200 baud** and press `EN`/`RST`. You should see:
   ```text
   ==========================
   SMART HOME AUTOMATION
   ==========================
   WiFi Name: YOUR_WIFI_SSID
   Password: YOUR_WIFI_PASSWORD
   Dashboard IP: 192.168.4.1
   Web Server Started
   ```

### Step 5️⃣ — Connect to the Dashboard

1. 📶 On your phone/laptop, connect to the WiFi network you set as `ssid` using your chosen `password` (minimum 8 characters).
2. 🌐 Open `http://192.168.4.1` in a browser (or the exact `Dashboard IP` printed in Serial Monitor).
3. 📊 Check `http://192.168.4.1/status` for live JSON values; the dashboard polls it every 2 seconds.

## How to Use the Project

- 💡 **Light:** use `LIGHT ON` / `LIGHT OFF` / `TOGGLE` on the dashboard or press the light button (GPIO 32).
- 🌀 **Fan:** starts in AUTO (DHT22-driven). Use `FAN ON` / `FAN OFF` or the fan button (GPIO 13) for manual control; press `AUTO MODE` on the dashboard to restore automation.
- 💧 **Pump:** starts in AUTO (HC-SR04-driven). Use `PUMP ON` / `PUMP OFF` for manual control; press `AUTO MODE` to restore automation.
- 🖥️ **Local display:** read temperature, humidity, relay states, and fan/pump modes on the OLED (updates every second).
- 🔁 **Restart:** power-cycle to reset all relays OFF with fan and pump back in AUTO mode and the WiFi AP available.

---

## Project Images and Demonstration

![Smart Home Automation Project](images/Project_Image.png)

> [!NOTE]
> Only `images/Project_Image.png` is currently committed. A dedicated circuit schematic image and web dashboard screenshot are **not** included in the repository yet; the wiring and architecture are documented above with Mermaid diagrams.

## Safety Considerations

- ⚡ **Mains voltage is dangerous.** When switching AC loads (110/230 V), use a properly rated relay module and insulated enclosure, keep low-voltage wiring isolated from mains, and consult a qualified electrician.
- 🔌 **Never power loads from ESP32 GPIO pins** — GPIO pins supply only a few milliamps; use relays and an external supply sized for the loads.
- 📏 **Level-shift the HC-SR04 Echo** (~5 V) to 3.3 V with a resistor divider before GPIO 19 to avoid damaging the ESP32.
- 💧 **Pump fail-safe:** because an invalid ultrasonic reading leaves the pump in its last state, use an independent float switch or cutoff for unattended tanks.
- 🛡️ Add a fuse or circuit breaker sized for the load circuit and provide strain relief on all external wiring.

## Troubleshooting

| Symptom | Likely Cause / Fix |
| --- | --- |
| 🌡️ `Temp: ERROR` / `DHT22: Error` | Wrong DHT pin, missing 4.7 kΩ pull-up, or loose wiring |
| 📏 `Sensor Error` / `Ultrasonic: Error` | Echo not level-shifted, bad wiring, or object out of 0–400 cm range |
| 🖥️ `"OLED initialization failed"` | Wrong I2C address (try `0x3D`), swapped SDA/SCL, or missing common GND |
| 🔌 Relay clicks but load stays off | Load wired to `NC` instead of `NO`, or external supply not connected |
| 📶 Cannot see WiFi network | Check Serial Monitor for boot errors; confirm `WiFi.mode(WIFI_AP)` runs |
| ⬆️ Upload fails | Hold `BOOT` while uploading; check COM port and USB driver |
| 🔘 Button seems inverted | Buttons are `INPUT_PULLUP` (pressed = `LOW`): wire to **GND**, not 3.3 V |

## Future Improvements

The following are **roadmap ideas only — not implemented** in the current firmware:

- ⏱️ Pump fail-safe timeout that turns the pump OFF after consecutive invalid ultrasonic readings
- 🔐 Optional HTTP authentication or AP isolation for the control endpoints
- 📡 MQTT / home-assistant integration and optional NTP time sync
- 💾 Persisting WiFi credentials and thresholds in EEPROM/NVS or via a captive portal
- 📈 Sensor telemetry logging and OTA firmware updates
- 🔘 Restoring fan AUTO mode from a physical button (long-press)

## Contributing

Contributions are welcome. Fork the repository, create a feature branch, and open a pull request with a clear description of your change and how it was tested. Please keep the hardware pin mapping and existing behavior documented in this README in sync with any code changes, and follow the terms of the [MIT License](LICENSE).

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## Author

**Jay Agarwal** — [github.com/agarwaljay716](https://github.com/agarwaljay716)
