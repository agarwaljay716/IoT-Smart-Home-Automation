# 🏠 Smart Home Automation (ESP32)

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)

An ESP32-based smart home controller with a local web dashboard, OLED status display, physical push buttons, and automatic/manual control of lighting, a fan, and a water pump.

🖼️ ![Smart Home Automation Project](images/Project_Image.png)

## ✨ Features

- 🌐 **Web dashboard** served over an ESP32 WiFi access point (no internet or router required)
- 🔌 **4-channel relay control** for light, fan, water pump, and one spare channel
- 🌡️ **DHT22** temperature and humidity monitoring with automatic fan control (hysteresis)
- 📏 **HC-SR04** ultrasonic distance sensing with automatic water pump control (hysteresis)
- 🖥️ **SSD1306 OLED (128x64, I2C)** local status display
- 🔘 **Physical push buttons** with 50 ms debounce for light and fan
- 🔄 Manual web/button control overrides automatic mode; auto mode can be re-enabled

## 🧩 System Architecture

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

## 🧰 Components (Bill of Materials)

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
| 11 | ⚡ resistors (voltage divider for Echo) | 2 | 1 kΩ + 2 kΩ (or 4.7 kΩ + 10 kΩ) — see wiring notes |
| 12 | 🔌 USB cable + PC | 1 | For uploading the sketch and Serial Monitor |
| 13 | 🛡️ Fuse / circuit breaker | 1 | Optional, sized for the load circuit (recommended for mains AC) |

⚠️ **Safety:** Mains voltage (110/230 V AC) is dangerous. If switching AC loads, use a properly rated relay module and enclosure, keep low-voltage wiring isolated from mains, and consult a qualified electrician. Never power a fan or pump directly from an ESP32 GPIO pin — GPIO pins supply only a few milliamps.

## 🔌 Complete Connections / Wiring

### 📡 ESP32 ↔ Sensors, Buttons & OLED (Low-Voltage Side)

| ESP32 GPIO | Connect to | Signal / Notes |
| --- | --- | --- |
| `GPIO 26` | 🔌 Relay IN1 — 💡 Light | Relay trigger (`LOW` = ON) |
| `GPIO 27` | 🔌 Relay IN2 — 🌀 Fan | Relay trigger (`LOW` = ON) |
| `GPIO 25` | 🔌 Relay IN3 — 💧 Pump | Relay trigger (`LOW` = ON) |
| `GPIO 33` | 🔌 Relay IN4 — ⚪ Spare | Initialized OFF, unused in logic |
| `GPIO 4` | 🌡️ DHT22 DATA | Digital input, 4.7 kΩ pull-up to 3.3 V if module lacks one |
| `GPIO 32` | 🔘 Light button | One side to GPIO, other side to **GND** (`INPUT_PULLUP`) |
| `GPIO 13` | 🔘 Fan button | One side to GPIO, other side to **GND** (`INPUT_PULLUP`) |
| `GPIO 23` | 📏 HC-SR04 TRIG | Output trigger pulse |
| `GPIO 19` | 📏 HC-SR04 ECHO | Input via 3.3 V level divider (below) |
| `GPIO 21` | 🖥️ OLED SDA | I2C data |
| `GPIO 22` | 🖥️ OLED SCL | I2C clock |
| `3V3` | 🖥️ OLED VCC, 🌡️ DHT22 VCC (if 3.3 V module) | 3.3 V rail |
| `5V` (VIN) | 📏 HC-SR04 VCC, 🔌 relay module VCC (if 5 V coil) | Only when powered via USB/VIN |
| `GND` | Common ground for **all** modules | Must be shared with external supply |

### 🔌 Relay Output Side (Loads)

Each relay channel is a mechanical switch with `COM`, `NO` (normally open), and `NC` (normally closed) terminals:

| Relay Channel | ESP32 Control | Load Wiring |
| --- | --- | --- |
| 💡 IN1 — Light | GPIO 26 | External supply `+` → `COM`, `NO` → Light `+`, Light `−` → Supply `−` |
| 🌀 IN2 — Fan | GPIO 27 | External supply `+` → `COM`, `NO` → Fan `+`, Fan `−` → Supply `−` |
| 💧 IN3 — Pump | GPIO 25 | External supply `+` → `COM`, `NO` → Pump `+`, Pump `−` → Supply `−` |
| ⚪ IN4 — Spare | GPIO 33 | Unconnected (reserved for future use) |

Because the relay is **active-low**, `setX(true)` drives `LOW` to energize the coil and close `COM`–`NO`. All relay outputs are forced OFF at startup (`HIGH`).

### 📏 HC-SR04 Echo Level Divider

The HC-SR04 Echo pin outputs ~5 V, which can damage a 3.3 V ESP32 input. Use a resistor divider:

```mermaid
flowchart LR
    E["📏 HC-SR04 ECHO<br/>~5 V"] -->|"1 kΩ"| M["📍 Junction"]
    M -->|"2 kΩ"| G["⏚ GND"]
    M -->|"~3.3 V"| P["🧠 ESP32 GPIO 19"]
```

### 🧭 Full Wiring Diagram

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
    D <-->|DATA + 4.7 kΩ pull-up| DHT
    B <-->|to GND| BTNS
    U <-->|TRIG / ECHO| SR
    I <-->|I2C SDA / SCL| OLED
```

## 📚 Required Libraries

Install via the Arduino Library Manager:

- 📦 WiFi (bundled with ESP32 core)
- 📦 WebServer (bundled with ESP32 core)
- 📦 Wire (bundled with ESP32 core)
- 🌡️ `DHT` (Adafruit DHT sensor library)
- 🎨 `Adafruit GFX Library`
- 🖥️ `Adafruit SSD1306`

Board platform: **esp32 by Espressif Systems**.

## 🛠️ Build From Scratch — Step-by-Step Guide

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
5. 🔘 Wire each push button between its GPIO (`32` light, `13` fan) and GND. No external resistor needed (`INPUT_PULLUP`).
6. 🔌 Wire the relay inputs: `IN1 → GPIO 26`, `IN2 → GPIO 27`, `IN3 → GPIO 25`, `IN4 → GPIO 33`, plus relay `VCC`/`GND` as required by your module.

### Step 3️⃣ — Wire the Loads (Power Off!)

1. ⚠️ Disconnect all power before wiring loads.
2. For each of the three loads, run the external supply positive to the relay `COM`, `NO` to the load positive, and load negative back to the supply negative.
3. Leave channel 4 (`IN4` / spare) unconnected.
4. 🔎 Double-check for shorts, bare wires, and that load voltage/current stays within relay ratings.

### Step 4️⃣ — Upload the Firmware

1. 📂 Open `Code.ino` in Arduino IDE.
2. ⚙️ Edit the `ssid` and `password` placeholders, and optionally adjust thresholds (`TEMP_ON`, `TEMP_OFF`, `HUM_ON`, `HUM_OFF`, `PUMP_ON_DISTANCE`, `PUMP_OFF_DISTANCE`) and pin defines at the top of the file.
3. ⬆️ Click **Verify**, then **Upload** (hold `BOOT` on the ESP32 if upload fails to enter bootloader mode).
4. 🖨️ Open **Serial Monitor** at **115200 baud** and press `EN`/`RST`. You should see:

```text
==========================
SMART HOME AUTOMATION
==========================
WiFi Name: YOUR_WIFI_SSID
Password: YOUR_WIFI_PASSWORD
Dashboard IP: 192.168.4.1
Web Server Started
```

### Step 5️⃣ — Connect & Test

1. 📶 On your phone/laptop, connect to the WiFi network you set as `ssid` using your chosen `password` (minimum 8 characters).
2. 🌐 Open `http://192.168.4.1` in a browser (or the exact `Dashboard IP` printed in Serial Monitor).
3. 🧪 Test each control:
   - 💡 `LIGHT ON` / `LIGHT OFF` / `TOGGLE` and the light button (GPIO 32) — verify the relay clicks and the lamp switches.
   - 🌀 `FAN ON` / `FAN OFF` → `AUTO MODE`, and the fan button (GPIO 13) — button switches fan to MANUAL.
   - 💧 `PUMP ON` / `PUMP OFF` → `AUTO MODE` — check distance reading changes when you move an object in front of the HC-SR04.
4. 📊 Check `http://192.168.4.1/status` for live JSON values; the dashboard polls it every 2 seconds.
5. 🖥️ Verify the OLED shows temperature, humidity, light, fan (+ mode), and pump (+ mode), updating every second.

### Step 6️⃣ — Enclose & Deploy (Optional)

1. 🧱 Move the breadboard circuit onto perfboard or stripboard and mount everything in an insulated enclosure.
2. 🧲 Position the DHT22 away from heat sources (fan/relay/pump) for accurate readings and point the HC-SR04 at the water tank surface.
3. 🛡️ Add strain relief, a fuse on the load supply, and clear labeling of terminals.
4. 🔁 Power-cycle to confirm the system starts with all relays OFF, fan/pump in AUTO, and the WiFi AP available.

### 🆘 Troubleshooting

| Symptom | Likely Cause / Fix |
| --- | --- |
| 🌡️ `Temp: ERROR` / `DHT22: Error` | Wrong DHT pin, missing 4.7 kΩ pull-up, or loose wiring |
| 📏 `Sensor Error` / `Ultrasonic: Error` | Echo not level-shifted, bad wiring, or object out of 0–400 cm range |
| 🖥️ `"OLED initialization failed"` | Wrong I2C address (try `0x3D`), swapped SDA/SCL, or missing common GND |
| 🔌 Relay clicks but load stays off | Load wired to `NC` instead of `NO`, or external supply not connected |
| 📶 Cannot see WiFi network | Check Serial Monitor for boot errors; confirm `WiFi.mode(WIFI_AP)` runs |
| ⬆️ Upload fails | Hold `BOOT` while uploading; check COM port and USB driver |
| 🔘 Button seems inverted | Buttons are `INPUT_PULLUP` (pressed = `LOW`): wire to **GND**, not 3.3 V |

## ⚙️ Automation Logic

### 🌀 Fan (DHT22, read every 2500 ms, AUTO by default)

- 🔥 Turns **ON** when temperature >= `30.0 °C` **or** humidity >= `70.0 %`
- ❄️ Turns **OFF** when temperature <= `28.0 °C` **and** humidity <= `65.0 %`
- ⚠️ Turns OFF if the DHT22 reading is invalid
- 🔘 Pressing the physical fan button or using `FAN ON` / `FAN OFF` switches to MANUAL; `AUTO MODE` restores automation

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

### 💧 Water Pump (HC-SR04, read every 300 ms, AUTO by default)

- 🌊 Turns **ON** when distance > `10.0 cm`
- 🛑 Turns **OFF** when distance <= `3.0 cm`
- ➖ Between 3 and 10 cm, the previous state is held
- 🎛️ Manual commands switch to MANUAL; `/pump/auto` restores automation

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

### 💡 Light

🎛️ Manual only, via physical button or web dashboard.

## 🔁 Main Loop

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

## 📶 WiFi, Dashboard & API

The ESP32 starts in access point mode:

- 📛 **SSID:** whatever you set for `ssid` in `Code.ino` (default placeholder: `YOUR_WIFI_SSID`)
- 🔐 **Password:** whatever you set for `password` in `Code.ino` (minimum 8 characters)
- 🌐 **Dashboard:** `http://192.168.4.1` (default `WiFi.softAPIP()`)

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

| Endpoint | Action |
| --- | --- |
| `GET /` | 🖥️ Web dashboard HTML |
| `GET /status` | 📊 Live JSON status (`light`, `fan`, `pump`, `auto`, `pumpAuto`, `ultrasonicValid`, `distance`, `dhtValid`, `temp`, `humidity`) |
| `GET /light/on`, `/light/off`, `/light/toggle` | 💡 Control light relay |
| `GET /fan/on`, `/fan/off`, `/fan/auto` | 🌀 Control fan (manual or auto) |
| `GET /pump/on`, `/pump/off`, `/pump/auto` | 💧 Control pump (manual or auto) |

## 🖥️ OLED Display

Updates every 1000 ms (if detected at address `0x3C`) showing:

- 🌡️ Temperature
- 💧 Humidity
- 💡 Light state
- 🌀 Fan state + mode
- 🚰 Pump state + mode

If OLED initialization fails, the sketch continues and logs `"OLED initialization failed"` to Serial.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
