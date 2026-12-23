/*
 * ============================================================================
 * SMART HOME AUTOMATION — ESP32
 * ============================================================================
 * Version:       1.0.0
 * Target:        ESP32 (Espressif Arduino core)
 * Description:   Local WiFi-controlled smart home controller with:
 *                  - 4-channel active-low relay module (light, fan, pump, spare)
 *                  - DHT22 temperature/humidity sensor + automatic fan control
 *                  - HC-SR04 ultrasonic sensor + automatic water pump control
 *                  - SSD1306 128x64 I2C OLED local status display
 *                  - 2 physical debounced push buttons (light and fan)
 *                  - Mobile-friendly web dashboard served from ESP32 Access Point
 *
 * Wiring summary (see README.md for full pinout and load wiring):
 *   GPIO 26 -> Relay IN1 (Light)       GPIO 4  -> DHT22 DATA
 *   GPIO 27 -> Relay IN2 (Fan)         GPIO 32 -> Light button (to GND)
 *   GPIO 25 -> Relay IN3 (Pump)        GPIO 13 -> Fan button (to GND)
 *   GPIO 33 -> Relay IN4 (Spare)       GPIO 23 -> HC-SR04 TRIG
 *   GPIO 21 -> OLED SDA                GPIO 19 -> HC-SR04 ECHO (3.3V divider!)
 *   GPIO 22 -> OLED SCL
 *
 * IMPORTANT:
 *   - Relays are ACTIVE-LOW: LOW energizes the coil (ON), HIGH de-energizes (OFF).
 *   - HC-SR04 ECHO outputs ~5V; use a resistor divider before GPIO 19.
 *   - Change the ssid / password placeholders below before deploying.
 *   - Never power loads directly from ESP32 GPIO pins.
 * ============================================================================
 */

#include <WiFi.h>             // ESP32 WiFi (Access Point mode)
#include <WebServer.h>        // HTTP web server on port 80
#include <DHT.h>              // Adafruit DHT sensor library
#include <Wire.h>             // I2C bus for the OLED display
#include <Adafruit_GFX.h>     // Adafruit graphics core
#include <Adafruit_SSD1306.h> // SSD1306 OLED driver
#include <math.h>             // isnan() for validating sensor readings

// ============================================================================
// 1. WIFI CONFIGURATION
// ============================================================================

// The board creates its own WiFi network, so no router or internet is needed.
// Replace these placeholders with your own SSID and an 8+ character password.
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Listen for HTTP requests on the standard port 80.
WebServer server(80);

// ============================================================================
// 2. PIN CONFIGURATION
// ============================================================================

// Four-channel relay module (active-low inputs)
#define LIGHT_RELAY 26   // Relay IN1 -> lighting circuit
#define FAN_RELAY   27   // Relay IN2 -> fan circuit
#define PUMP_RELAY  25   // Relay IN3 -> water pump circuit
#define SPARE_RELAY 33   // Relay IN4 -> reserved for future use

// DHT22 temperature and humidity sensor
#define DHT_PIN 4
#define DHT_TYPE DHT22

// Physical push buttons (wired from GPIO to GND, using internal pull-ups)
#define LIGHT_BUTTON 32
#define FAN_BUTTON   13

// Ultrasonic distance sensor HC-SR04
#define TRIG_PIN 23      // Output: sends 10 us trigger pulse
#define ECHO_PIN 19      // Input:  measures echo pulse width (use 3.3V divider)

// OLED display over I2C (ESP32 default I2C pins)
#define OLED_SDA 21
#define OLED_SCL 22

// ============================================================================
// 3. OLED CONFIGURATION
// ============================================================================

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

#define OLED_RESET   -1       // No separate reset pin (shared with ESP32 EN)
#define OLED_ADDRESS 0x3C     // Common I2C address; some modules use 0x3D

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// Set to true only if display.begin() succeeds; guards all OLED drawing calls.
bool oledAvailable = false;

// ============================================================================
// 4. SENSOR OBJECTS
// ============================================================================

DHT dht(DHT_PIN, DHT_TYPE);

// ============================================================================
// 5. RELAY CONFIGURATION
// ============================================================================

// Most 4-channel relay boards are active-low (driven by an optocoupler).
#define RELAY_ON  LOW
#define RELAY_OFF HIGH

// ============================================================================
// 6. FAN AUTOMATION SETTINGS (DHT22)
// ============================================================================

// Two thresholds per variable create hysteresis, preventing rapid on/off
// cycling when temperature or humidity hovers near a single setpoint.
float TEMP_ON  = 30.0;  // Turn fan ON at or above 30.0 °C
float TEMP_OFF = 28.0;  // Turn fan OFF at or below 28.0 °C

float HUM_ON   = 70.0;  // Turn fan ON at or above 70.0 % RH
float HUM_OFF  = 65.0;  // Turn fan OFF at or below 65.0 % RH

// ============================================================================
// 7. WATER PUMP AUTOMATION SETTINGS (HC-SR04)
// ============================================================================

// The sensor points down into a tank: a large distance means the water level
// is low (pump ON); a small distance means the tank is full (pump OFF).
float PUMP_ON_DISTANCE  = 10.0;  // cm: distance > 10 cm -> pump ON
float PUMP_OFF_DISTANCE = 3.0;   // cm: distance <= 3 cm -> pump OFF

float distanceCm = 0;            // Latest valid distance in centimetres
bool ultrasonicValid = false;    // True only for readings in (0, 400] cm

// Pump mode: true = automatic (sensor-driven), false = manual (web command).
bool pumpAutoMode = true;

// ============================================================================
// 8. SYSTEM VARIABLES
// ============================================================================

// Current relay states (kept in sync with the physical relay pins).
bool lightState = false;
bool fanState   = false;
bool pumpState  = false;

// Fan mode: true = automatic (DHT22), false = manual (button or web command).
bool fanAutoMode = true;

// Latest sensor values; NAN indicates "no valid reading yet".
float temperature = NAN;
float humidity    = NAN;
bool  dhtValid    = false;

// Non-blocking scheduling timestamps (millis() based, avoiding delay()).
unsigned long lastDHTRead        = 0;
unsigned long lastOLEDUpdate     = 0;
unsigned long lastUltrasonicRead = 0;
unsigned long lastErrorLog       = 0;

// Polling intervals in milliseconds.
const unsigned long DHT_INTERVAL        = 2500;
const unsigned long OLED_INTERVAL       = 1000;
const unsigned long ULTRASONIC_INTERVAL = 300;
const unsigned long ERROR_LOG_INTERVAL  = 2000;

// ============================================================================
// 9. BUTTON DEBOUNCE STATE
// ============================================================================

// Buttons use INPUT_PULLUP: unpressed = HIGH, pressed (to GND) = LOW.
bool lastLightReading  = HIGH;
bool lastFanReading    = HIGH;
bool stableLightState  = HIGH;
bool stableFanState    = HIGH;

unsigned long lightDebounceTime = 0;
unsigned long fanDebounceTime   = 0;

const unsigned long DEBOUNCE_DELAY = 50;  // ms of stability before accepting a press

// ============================================================================
// 10. RELAY CONTROL FUNCTIONS
// ============================================================================

/*
 * setLight / setFan / setPump
 * Update both the cached state variable and the corresponding relay pin.
 * Because relays are active-low, 'true' drives the pin LOW to energize.
 */
void setLight(bool state) {
  lightState = state;
  digitalWrite(LIGHT_RELAY, state ? RELAY_ON : RELAY_OFF);
}

void setFan(bool state) {
  fanState = state;
  digitalWrite(FAN_RELAY, state ? RELAY_ON : RELAY_OFF);
}

void setPump(bool state) {
  pumpState = state;
  digitalWrite(PUMP_RELAY, state ? RELAY_ON : RELAY_OFF);
}

// ============================================================================
// 11. DHT22 READING AND FAN AUTOMATION
// ============================================================================

/*
 * updateDHT()
 * Reads temperature (°C) and relative humidity (%) from the DHT22.
 * In AUTO mode, applies hysteresis-based fan control:
 *   ON  if temp >= TEMP_ON  OR humidity >= HUM_ON
 *   OFF if temp <= TEMP_OFF AND humidity <= HUM_OFF
 *   Otherwise the current fan state is maintained.
 * If the sensor returns NAN, the fan is switched OFF in AUTO mode as a
 * fail-safe and dhtValid is cleared so the UI shows "ERROR".
 */
void updateDHT() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {

    dhtValid = false;

    if (fanAutoMode) {
      setFan(false);
    }

    return;
  }

  dhtValid = true;
  temperature = t;
  humidity = h;

  if (fanAutoMode) {

    if (temperature >= TEMP_ON ||
        humidity >= HUM_ON) {

      setFan(true);
    }

    else if (temperature <= TEMP_OFF &&
             humidity <= HUM_OFF) {

      setFan(false);
    }
  }
}

// ============================================================================
// 12. ULTRASONIC SENSOR AND PUMP AUTOMATION
// ============================================================================

/*
 * updateUltrasonic()
 * Sends a 10 us trigger pulse to the HC-SR04 and measures the HIGH echo time.
 * Distance (cm) = duration (us) * 0.0343 cm/us / 2  (round trip).
 * Valid range: 0 < distance <= 400 cm.
 * In AUTO mode:
 *   distance >  PUMP_ON_DISTANCE  -> pump ON
 *   distance <= PUMP_OFF_DISTANCE -> pump OFF
 *   between the two thresholds    -> hold previous state (hysteresis)
 * Manual mode always takes priority over automatic control.
 *
 * NOTE: pulseIn() blocks up to 30 ms while waiting for an echo. Under normal
 * conditions an echo returns in < 1 ms; the full timeout only occurs on error.
 */
void updateUltrasonic() {

  // Send 10 us trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  // Measure echo pulse width (30 ms timeout ~= 5 m maximum range)
  unsigned long duration = pulseIn(
    ECHO_PIN,
    HIGH,
    30000
  );

  // A zero duration means no echo was received
  if (duration == 0) {

    ultrasonicValid = false;

    // Throttle error logging to avoid flooding the Serial Monitor
    if (millis() - lastErrorLog >= ERROR_LOG_INTERVAL) {
      lastErrorLog = millis();
      Serial.println("Ultrasonic Sensor Error");
    }

    return;
  }

  // Speed of sound ~= 0.0343 cm/us; divide by 2 for the round trip
  float newDistance = duration * 0.0343 / 2.0;

  if (newDistance <= 0 || newDistance > 400) {

    ultrasonicValid = false;

    return;
  }

  distanceCm = newDistance;
  ultrasonicValid = true;

  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.println(" cm");

  // Automatic pump control only runs in AUTO mode
  if (pumpAutoMode) {

    // Tank level low (long distance): turn pump ON
    if (distanceCm > PUMP_ON_DISTANCE) {

      setPump(true);
    }

    // Tank full (short distance): turn pump OFF
    else if (distanceCm <= PUMP_OFF_DISTANCE) {

      setPump(false);
    }

    // Between PUMP_OFF_DISTANCE and PUMP_ON_DISTANCE:
    // maintain the previous pump state.
  }
}

// ============================================================================
// 13. PHYSICAL PUSH BUTTON CONTROL
// ============================================================================

/*
 * checkButtons()
 * Debounces the two push buttons using millis() (non-blocking).
 * A state change must remain stable for DEBOUNCE_DELAY before it is accepted;
 * a press is detected on a falling edge (HIGH -> LOW).
 * - Light button: toggles the light relay.
 * - Fan button:   forces MANUAL mode and toggles the fan.
 *                 AUTO mode can only be restored via the web dashboard.
 */
void checkButtons() {

  unsigned long now = millis();

  bool lightReading = digitalRead(LIGHT_BUTTON);
  bool fanReading   = digitalRead(FAN_BUTTON);

  // ---- LIGHT BUTTON ----
  if (lightReading != lastLightReading) {
    lightDebounceTime = now;
  }

  if (now - lightDebounceTime > DEBOUNCE_DELAY) {

    if (lightReading != stableLightState) {

      stableLightState = lightReading;

      if (stableLightState == LOW) {
        setLight(!lightState);
      }
    }
  }

  lastLightReading = lightReading;

  // ---- FAN BUTTON ----
  if (fanReading != lastFanReading) {
    fanDebounceTime = now;
  }

  if (now - fanDebounceTime > DEBOUNCE_DELAY) {

    if (fanReading != stableFanState) {

      stableFanState = fanReading;

      if (stableFanState == LOW) {
        fanAutoMode = false;
        setFan(!fanState);
      }
    }
  }

  lastFanReading = fanReading;
}

// ============================================================================
// 14. OLED DISPLAY
// ============================================================================

/*
 * updateOLED()
 * Redraws the 128x64 status screen once per second (only if initialized).
 * Shows temperature, humidity, light state, fan state + mode, pump state + mode.
 */
void updateOLED() {

  if (!oledAvailable) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("SMART HOME SYSTEM");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  // Temperature
  display.setCursor(0, 15);
  display.print("Temp: ");
  if (dhtValid) {
    display.print(temperature, 1);
    display.println(" C");
  } else {
    display.println("ERROR");
  }

  // Humidity
  display.setCursor(0, 25);
  display.print("Humidity: ");
  if (dhtValid) {
    display.print(humidity, 1);
    display.println("%");
  } else {
    display.println("ERROR");
  }

  // Light (manual only)
  display.setCursor(0, 35);
  display.print("Light: ");
  display.println(lightState ? "ON" : "OFF");

  // Fan + mode
  display.setCursor(0, 45);
  display.print("Fan: ");
  display.print(fanState ? "ON" : "OFF");
  display.print(" ");
  display.println(fanAutoMode ? "AUTO" : "MANUAL");

  // Pump + mode
  display.setCursor(0, 55);
  display.print("Pump: ");
  display.print(pumpState ? "ON" : "OFF");
  display.print(" ");
  display.print(pumpAutoMode ? "AUTO" : "MANUAL");

  display.display();
}

// ============================================================================
// 15. MOBILE DASHBOARD HTML (STORED IN FLASH / PROGMEM)
// ============================================================================

/*
 * Keeping the ~11 KB HTML page in program memory (flash) instead of building
 * a heap String on every request prevents memory fragmentation over time.
 * The page polls /status every 2 seconds and sends commands via fetch().
 */
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>Smart Home Automation</title>

<style>

* {
  box-sizing: border-box;
}

body {
  margin: 0;
  padding: 20px;
  font-family: Arial, sans-serif;
  background: #101827;
  color: white;
}

.container {
  max-width: 650px;
  margin: auto;
}

h1 {
  color: #38bdf8;
  text-align: center;
}

.subtitle {
  color: #94a3b8;
  text-align: center;
}

.card {
  background: #1e293b;
  padding: 20px;
  margin: 18px 0;
  border-radius: 15px;
  box-shadow: 0 4px 12px #0004;
}

h2 {
  color: #38bdf8;
  margin-top: 0;
}

.value {
  font-size: 26px;
  font-weight: bold;
  color: #38bdf8;
  margin: 12px 0;
}

button {
  padding: 13px 18px;
  margin: 5px;
  border: none;
  border-radius: 9px;
  color: white;
  background: #0284c7;
  font-size: 15px;
  cursor: pointer;
}

.off {
  background: #475569;
}

.auto {
  background: #16a34a;
}

.pumpOn {
  background: #16a34a;
}

.pumpOff {
  background: #dc2626;
}

.status {
  color: #22c55e;
  font-weight: bold;
}

.footer {
  text-align: center;
  color: #94a3b8;
  margin-top: 25px;
}

</style>

</head>

<body>

<div class="container">

<h1>SMART HOME</h1>

<p class="subtitle">
ESP32 Home Automation Dashboard
</p>

<!-- LIGHT CONTROL -->

<div class="card">

<h2>Smart Lighting</h2>

<p id="lightStatus">Loading...</p>

<button onclick="sendCommand('/light/on')">
LIGHT ON
</button>

<button class="off"
onclick="sendCommand('/light/off')">
LIGHT OFF
</button>

<button onclick="sendCommand('/light/toggle')">
TOGGLE
</button>

</div>

<!-- FAN CONTROL -->

<div class="card">

<h2>Smart Fan</h2>

<p id="fanStatus">Loading...</p>

<p id="fanMode">Mode: --</p>

<button onclick="sendCommand('/fan/on')">
FAN ON
</button>

<button class="off"
onclick="sendCommand('/fan/off')">
FAN OFF
</button>

<button class="auto"
onclick="sendCommand('/fan/auto')">
AUTO MODE
</button>

</div>

<!-- PUMP CONTROL -->

<div class="card">

<h2>Water Pump Control</h2>

<p id="pumpStatus">Loading...</p>

<p id="pumpMode">Mode: --</p>

<button class="pumpOn"
onclick="sendCommand('/pump/on')">
PUMP ON
</button>

<button class="pumpOff"
onclick="sendCommand('/pump/off')">
PUMP OFF
</button>

<button class="auto"
onclick="sendCommand('/pump/auto')">
AUTO MODE
</button>

<p>Ultrasonic Distance:</p>

<div class="value" id="distance">
-- cm
</div>

<p id="ultrasonicStatus">
Ultrasonic Sensor: --
</p>

<p class="subtitle">
Manual browser control has priority over automatic control.
</p>

</div>

<!-- TEMPERATURE AND HUMIDITY -->

<div class="card">

<h2>Environment Monitoring</h2>

<p>Temperature</p>

<div class="value" id="temperature">
-- C
</div>

<p>Humidity</p>

<div class="value" id="humidity">
-- %
</div>

<p id="dhtStatus">
DHT22: --
</p>

</div>

<!-- SYSTEM STATUS -->

<div class="card">

<h2>System Status</h2>

<p id="systemStatus">Connected</p>

<p id="oledInfo">
OLED: Connected locally
</p>

</div>

<div class="footer">

ESP32 SMART HOME AUTOMATION

<br><br>

Local WiFi Control Dashboard

</div>

</div>

<script>

// ===================================
// SEND COMMAND TO ESP32
// ===================================

function sendCommand(url) {

  fetch(url)

  .then(response => {

    if (!response.ok) {
      throw new Error("Command failed");
    }

    return response.text();

  })

  .then(() => {

    updateDashboard();

  })

  .catch(error => {

    alert("ESP32 connection error");

    console.log(error);

  });

}

// ===================================
// UPDATE LIVE DASHBOARD
// ===================================

function updateDashboard() {

  fetch('/status')

  .then(response => response.json())

  .then(data => {

    // LIGHT
    document.getElementById('lightStatus').innerHTML =
      'Light: ' + (data.light ? 'ON' : 'OFF');

    // FAN
    document.getElementById('fanStatus').innerHTML =
      'Fan: ' + (data.fan ? 'ON' : 'OFF');

    document.getElementById('fanMode').innerHTML =
      'Mode: ' + (data.auto ? 'AUTO' : 'MANUAL');

    // PUMP
    document.getElementById('pumpStatus').innerHTML =
      'Pump: ' + (data.pump ? 'ON' : 'OFF');

    document.getElementById('pumpMode').innerHTML =
      'Pump Mode: ' +
      (data.pumpAuto ? 'AUTO' : 'MANUAL');

    // ULTRASONIC DISTANCE
    document.getElementById('distance').innerHTML =
      data.ultrasonicValid
      ? data.distance + ' cm'
      : 'Sensor Error';

    document.getElementById('ultrasonicStatus').innerHTML =
      'Ultrasonic Sensor: ' +
      (data.ultrasonicValid ? 'Connected' : 'Error');

    // TEMPERATURE
    document.getElementById('temperature').innerHTML =
      data.dhtValid ? data.temp + ' C' : 'Sensor Error';

    document.getElementById('humidity').innerHTML =
      data.dhtValid ? data.humidity + ' %' : 'Sensor Error';

    document.getElementById('dhtStatus').innerHTML =
      'DHT22: ' + (data.dhtValid ? 'Connected' : 'Error');

    document.getElementById('systemStatus').innerHTML =
      'ESP32: Connected';

  })

  .catch(error => {

    document.getElementById('systemStatus').innerHTML =
      'ESP32: Disconnected';

  });

}

// Refresh dashboard every 2 seconds
setInterval(updateDashboard, 2000);

updateDashboard();

</script>

</body>

</html>

)rawliteral";

// ============================================================================
// 16. WEB SERVER ROUTES
// ============================================================================

/*
 * setupWebServer()
 * Registers all HTTP GET endpoints and starts the server.
 * Control routes immediately switch the associated device to MANUAL mode
 * (except the /light routes, which are always manual), while the auto
 * routes restore automatic control.
 */
void setupWebServer() {

  // Main dashboard (served directly from flash)
  server.on("/", HTTP_GET, []() {
    server.send_P(200, PSTR("text/html"), DASHBOARD_HTML);
  });

  // ---- LIGHT CONTROL ----
  server.on("/light/on", HTTP_GET, []() {
    setLight(true);
    server.send(200, "text/plain", "Light ON");
  });

  server.on("/light/off", HTTP_GET, []() {
    setLight(false);
    server.send(200, "text/plain", "Light OFF");
  });

  server.on("/light/toggle", HTTP_GET, []() {
    setLight(!lightState);
    server.send(200, "text/plain", "Light Toggled");
  });

  // ---- FAN CONTROL ----
  server.on("/fan/on", HTTP_GET, []() {
    fanAutoMode = false;
    setFan(true);
    server.send(200, "text/plain", "Fan ON");
  });

  server.on("/fan/off", HTTP_GET, []() {
    fanAutoMode = false;
    setFan(false);
    server.send(200, "text/plain", "Fan OFF");
  });

  server.on("/fan/auto", HTTP_GET, []() {
    fanAutoMode = true;
    updateDHT();  // Apply automation immediately using the latest reading
    server.send(200, "text/plain", "AUTO MODE");
  });

  // ---- PUMP MANUAL CONTROL ----
  server.on("/pump/on", HTTP_GET, []() {
    pumpAutoMode = false;
    setPump(true);
    server.send(200, "text/plain", "Pump ON - MANUAL");
  });

  server.on("/pump/off", HTTP_GET, []() {
    pumpAutoMode = false;
    setPump(false);
    server.send(200, "text/plain", "Pump OFF - MANUAL");
  });

  // ---- PUMP AUTOMATIC MODE ----
  server.on("/pump/auto", HTTP_GET, []() {
    pumpAutoMode = true;

    // Immediately apply the latest valid ultrasonic reading, if any
    if (ultrasonicValid) {
      if (distanceCm > PUMP_ON_DISTANCE) {
        setPump(true);
      } else if (distanceCm <= PUMP_OFF_DISTANCE) {
        setPump(false);
      }
    }

    server.send(200, "text/plain", "Pump AUTO MODE");
  });

  // ---- LIVE STATUS (JSON for the dashboard) ----
  server.on("/status", HTTP_GET, []() {
    String json = "{";

    json += "\"light\":";
    json += (lightState ? "true" : "false");

    json += ",\"fan\":";
    json += (fanState ? "true" : "false");

    json += ",\"pump\":";
    json += (pumpState ? "true" : "false");

    json += ",\"auto\":";
    json += (fanAutoMode ? "true" : "false");

    json += ",\"pumpAuto\":";
    json += (pumpAutoMode ? "true" : "false");

    json += ",\"ultrasonicValid\":";
    json += (ultrasonicValid ? "true" : "false");

    json += ",\"distance\":";
    json += String(ultrasonicValid ? distanceCm : 0, 1);

    json += ",\"dhtValid\":";
    json += (dhtValid ? "true" : "false");

    json += ",\"temp\":";
    json += String(dhtValid ? temperature : 0, 1);

    json += ",\"humidity\":";
    json += String(dhtValid ? humidity : 0, 1);

    json += "}";

    server.send(200, "application/json", json);
  });

  server.begin();
  Serial.println("Web Server Started");
}

// ============================================================================
// 17. SETUP
// ============================================================================

/*
 * setup()
 * Runs once after power-on or reset:
 *   1. Configure pins (pinMode BEFORE digitalWrite to avoid relay glitches).
 *   2. Initialize sensors and OLED.
 *   3. Start the WiFi Access Point and web server.
 *   4. Default the pump to OFF in AUTO mode.
 */
void setup() {

  Serial.begin(115200);

  // ---- Relay pins: configure as OUTPUT first, then drive to OFF ----
  // Setting pinMode first ensures the active-low relay inputs are pulled HIGH
  // immediately, preventing a momentary relay click during boot.
  pinMode(LIGHT_RELAY, OUTPUT);
  pinMode(FAN_RELAY,   OUTPUT);
  pinMode(PUMP_RELAY,  OUTPUT);
  pinMode(SPARE_RELAY, OUTPUT);

  digitalWrite(LIGHT_RELAY, RELAY_OFF);
  digitalWrite(FAN_RELAY,   RELAY_OFF);
  digitalWrite(PUMP_RELAY,  RELAY_OFF);
  digitalWrite(SPARE_RELAY, RELAY_OFF);

  // ---- Buttons: internal pull-up means pressed = LOW ----
  pinMode(LIGHT_BUTTON, INPUT_PULLUP);
  pinMode(FAN_BUTTON,   INPUT_PULLUP);

  // ---- Ultrasonic sensor ----
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  // ---- DHT22 ----
  dht.begin();

  // ---- OLED over I2C ----
  Wire.begin(OLED_SDA, OLED_SCL);

  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {

    oledAvailable = true;

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    display.setCursor(0, 15);
    display.println("SMART HOME SYSTEM");

    display.setCursor(0, 30);
    display.println("Initializing...");

    display.display();

  } else {
    Serial.println("OLED initialization failed");
  }

  // ---- WiFi Access Point ----
  WiFi.mode(WIFI_AP);

  if (!WiFi.softAP(ssid, password)) {
    Serial.println("WiFi Access Point failed to start");
  }

  Serial.println();
  Serial.println("==========================");
  Serial.println("SMART HOME AUTOMATION");
  Serial.println("==========================");

  Serial.print("WiFi Name: ");
  Serial.println(ssid);

  Serial.print("Password: ");
  Serial.println(password);

  Serial.print("Dashboard IP: ");
  Serial.println(WiFi.softAPIP());

  // ---- Web server and pump defaults ----
  setupWebServer();

  setPump(false);
  pumpAutoMode = true;
}

// ============================================================================
// 18. MAIN LOOP
// ============================================================================

/*
 * loop()
 * Runs continuously. All timing is non-blocking (millis based):
 *   - Every cycle: HTTP requests, debounced buttons
 *   - Every 2500 ms: DHT22 read + fan automation
 *   - Every 300 ms:  HC-SR04 read + pump automation
 *   - Every 1000 ms: OLED refresh
 * yield() at the end lets the ESP32 WiFi stack run background tasks.
 */
void loop() {

  // Handle browser requests
  server.handleClient();

  // Physical buttons
  checkButtons();

  // DHT22 update
  if (millis() - lastDHTRead >= DHT_INTERVAL) {
    lastDHTRead = millis();
    updateDHT();
  }

  // Ultrasonic update
  if (millis() - lastUltrasonicRead >= ULTRASONIC_INTERVAL) {
    lastUltrasonicRead = millis();
    updateUltrasonic();
  }

  // OLED update
  if (millis() - lastOLEDUpdate >= OLED_INTERVAL) {
    lastOLEDUpdate = millis();
    updateOLED();
  }

  yield();
}
