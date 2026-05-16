# 🏫 Smart Room Monitoring System

An IoT system that monitors room occupancy, temperature, and humidity in real-time using an ESP32 simulated on Wokwi, sending data via MQTT to a Node-RED dashboard.

---

## 📐 System Architecture

```
┌─────────────────────────────┐
│         WOKWI SIM           │
│  ┌────────┐  ┌───────────┐  │
│  │ DHT22  │  │ HC-SR04   │  │
│  │Temp/Hum│  │Ultrasonic │  │
│  └───┬────┘  └─────┬─────┘  │
│      └──────┬───────┘        │
│         ┌───┴────┐           │
│         │ ESP32  │           │
│         └───┬────┘           │
└─────────────┼───────────────┘
              │ WiFi / MQTT
              ▼
     broker.hivemq.com
              │
              ▼
        Node-RED
     (Dashboard 2.0)
```

---

## 🔧 Hardware (Wokwi)

| Component | Model | Purpose |
|-----------|-------|---------|
| Microcontroller | ESP32 DevKit C V4 | Main controller |
| Temperature & Humidity | DHT22 | Reads temp/hum every 5s |
| Distance / People Counter | HC-SR04 Ultrasonic | Detects person entering room |
| Fan Indicator | LED (Pin D2) | Simulates fan ON/OFF |

### Pin Connections

**DHT22**
| DHT22 Pin | ESP32 Pin | Wire Color |
|-----------|-----------|------------|
| VCC | 3V3 | Red |
| GND | GND.1 | Black |
| SDA | D4 | Green |

**HC-SR04**
| HC-SR04 Pin | ESP32 Pin | Wire Color |
|-------------|-----------|------------|
| VCC | VIN (5V) | Red |
| GND | GND.2 | Black |
| TRIG | D5 | Orange |
| ECHO | D18 | Yellow |

---

## 🧠 People Counting Logic

The HC-SR04 detects presence and estimates the number of people using a duration-based approach:

```
Every 100ms:
  Measure distance
        │
  dist < 150cm? ──NO──→ reset zone flag
        │YES
  First time in zone? ──YES──→ record entry time
        │NO
  Stayed ≥ 1500ms AND cooldown ≥ 2000ms?
        │YES
  peopleCount++ (max 50)
  reset zone → wait for next person
```

**Key constants (tunable in `main.cpp`)**

| Constant | Value | Description |
|----------|-------|-------------|
| `DETECT_DISTANCE` | 150 cm | Zone boundary |
| `PRESENCE_MS` | 1500 ms | Min time to count as 1 person |
| `COOLDOWN_MS` | 2000 ms | Delay before counting again |
| `MAX_PEOPLE` | 50 | Room capacity |

---

## 📡 MQTT Topics

All topics use the base prefix `iot/room1/sahasakorn/`

| Topic | Direction | Type | Description |
|-------|-----------|------|-------------|
| `.../temp` | ESP32 → Node-RED | `float` | Temperature in °C |
| `.../hum` | ESP32 → Node-RED | `float` | Humidity in % |
| `.../people` | ESP32 → Node-RED | `int` | Raw people count (0–50) |
| `.../density` | ESP32 → Node-RED | `int` | Room density as % of max (0–100) |
| `.../fan_control` | Node-RED → ESP32 | `"ON"/"OFF"` | Fan LED control |

**Density formula:**
```
density (%) = (peopleCount / 50) × 100
```

---

## 📊 Node-RED Dashboard

**Broker:** `broker.hivemq.com:1883`
**Dashboard URL:** `http://localhost:1880/dashboard`

### Widgets

**Row 1 — 🌿 Environment Sensors** (4 gauges × width 3)

| Gauge | Source Topic | Range | Color Scale |
|-------|-------------|-------|-------------|
| Temperature | `.../temp` | 0–50°C | Green → Yellow (30°C) → Red (40°C) |
| Humidity | `.../hum` | 0–100% | Light green |
| Room Density | `.../density` | 0–100% | Green → Red (70%) |
| People in Room | `.../people` | 0–50 | Green → Yellow (35) → Red (45) |

**Row 2 — 📈 Live Trends**
- Line chart: Temperature vs Room Density over the last 1 hour

---

## 📁 File Structure

```
project/
├── diagram.json       # Wokwi circuit layout (ESP32 + DHT22 + HC-SR04)
├── platformio.ini     # PlatformIO build config
├── main.cpp           # ESP32 firmware
└── nodered_flow.json  # Node-RED dashboard flow (import this)
```

---

## 🚀 Getting Started

### 1. Simulate on Wokwi
1. Open [wokwi.com](https://wokwi.com) and create a new project
2. Replace `diagram.json` with the provided file
3. Add `main.cpp` and `platformio.ini`
4. Click **▶ Run** — the ESP32 will connect to WiFi and start publishing

### 2. Import Node-RED Flow
1. Open Node-RED → **☰ Menu → Import**
2. Upload `nodered_flow.json`
3. Click **Deploy**
4. Visit `http://localhost:1880/dashboard/room1`

### 3. Required Node-RED Package
```bash
cd ~/.node-red
npm install @flowfuse/node-red-dashboard
```

---

## 📺 Serial Monitor Output

```
[WiFi] Connecting.. Connected!
[MQTT] Connecting... Connected!
[LOG]  49.0cm| 0p|  0%|24.0C|40.0%

[+] People:  1/50

[LOG]  49.0cm| 1p|  2%|24.0C|40.0%

[+] People:  2/50

[LOG]  49.0cm| 2p|  4%|24.0C|40.0%
```

| Field | Meaning |
|-------|---------|
| `49.0cm` | Current ultrasonic distance |
| `2p` | People count |
| `4%` | Room density |
| `24.0C` | Temperature |
| `40.0%` | Humidity |

---

## 📚 Libraries Used

| Library | Version | Purpose |
|---------|---------|---------|
| `adafruit/DHT sensor library` | ^1.4.6 | DHT22 sensor reading |
| `adafruit/Adafruit Unified Sensor` | ^1.1.14 | Sensor abstraction |
| `knolleary/PubSubClient` | ^2.8 | MQTT client |
| `@flowfuse/node-red-dashboard` | 1.30.x | Dashboard UI |
