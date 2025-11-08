# Smart Home System - Quick Start Guide

## TL;DR - Get Started in 5 Minutes

### 1. Wokwi Setup (Choose One Method)

#### Method A: Two Separate Projects (Easiest)

**ESP32 Project:**
```
1. Go to https://wokwi.com
2. Click "New Project" → "ESP32"
3. Copy/paste contents of esp32_mqtt_bridge/esp32_mqtt_bridge.ino
4. Add libraries: PubSubClient, ArduinoJson
5. Click "Start Simulation"
```

**Arduino Mega Project:**
```
1. New Project → "Arduino Mega"
2. Copy/paste contents of arduino_mega_controller/arduino_mega_controller.ino
3. Add libraries: DHT sensor library, ArduinoJson, Keypad
4. Add components from diagram (or manually add sensors/actuators)
5. Click "Start Simulation"
```

### 2. React Dashboard Setup

```bash
cd web_dashboard
npm install
npm start
```

Open http://localhost:3000 in your browser.

### 3. Test It!

**In Wokwi (Arduino Mega):**
- Open Serial Monitor
- You should see JSON output every 2 seconds

**In Wokwi (ESP32):**
- Open Serial Monitor
- Should see "WiFi connected!" and "MQTT connected!"

**In Dashboard:**
- Connection status should show "Connected"
- Sensor values should update in real-time
- Click relay/LED buttons to test control

---

## Common Commands Reference

### MQTT Command Examples

**Turn on Relay 1:**
```json
{"relay1": true}
```

**Unlock door:**
```json
{"servo": 90}
```

**Turn on all LEDs:**
```json
{"allLEDs": true}
```

**Multiple commands at once:**
```json
{"relay1": true, "led2": true, "servo": 90}
```

### Keypad Usage

1. Enter PIN digits: `1`, `2`, `3`, `4`
2. Press `#` to submit
3. Correct PIN (1234): Door unlocks, green LED blinks
4. Wrong PIN: Buzzer sounds
5. Press `*` to clear input

---

## Pin Quick Reference

| Component | Pin | Notes |
|-----------|-----|-------|
| DHT22 | 2 | Temp/Humidity |
| PIR 1 & 2 | 3, 4 | Motion |
| LDR | A0 | Light sensor |
| Relays | 5-8 | Appliances |
| LEDs | 9-11 | R, G, B |
| Servo | 12 | Door lock |
| Buzzer | 13 | Alerts |
| Keypad | 22-28 | 4 rows + 3 cols |

---

## Default Settings

| Setting | Value |
|---------|-------|
| WiFi SSID | Wokwi-GUEST |
| WiFi Password | (none) |
| MQTT Broker | test.mosquitto.org |
| MQTT Port | 1883 (TCP), 8080 (WebSocket) |
| Serial Baud | 9600 (Mega), 115200 (ESP32 debug) |
| Keypad PIN | 1234 |

---

## Troubleshooting One-Liners

**ESP32 won't connect to WiFi:**
- Check SSID = "Wokwi-GUEST" with no password

**Arduino not sending data:**
- Verify Serial Monitor is set to 9600 baud

**Dashboard shows disconnected:**
- Make sure MQTT broker URL uses `ws://` (not `http://`)
- Check broker is `ws://test.mosquitto.org:8080`

**Sensors show 0 or NaN:**
- Wait 2-3 seconds for DHT22 to initialize

**Commands not working:**
- Check JSON format (all keys in quotes, proper commas)

---

## File Locations

```
SmartHome/
├── esp32_mqtt_bridge/esp32_mqtt_bridge.ino      ← ESP32 code
├── arduino_mega_controller/arduino_mega_controller.ino  ← Mega code
└── web_dashboard/src/App.js                     ← Dashboard code
```

---

## Testing Checklist

- [ ] ESP32 connects to WiFi
- [ ] ESP32 connects to MQTT broker
- [ ] Arduino outputs JSON to Serial
- [ ] Dashboard shows "Connected"
- [ ] Sensor values update every 2 seconds
- [ ] Relay buttons toggle on/off
- [ ] LED buttons work
- [ ] Servo responds to lock/unlock
- [ ] Keypad PIN works (1234#)

---

## Quick Modifications

**Change MQTT Broker:**
- ESP32: Line 18 → `mqtt_server`
- Dashboard: App.js line 23 → `MQTT_BROKER`

**Change Keypad PIN:**
- Arduino: Line 72 → `correctPin`

**Add sensor to JSON output:**
- Arduino: Find `sendSensorData()` function
- Add: `doc["my_sensor"] = sensorValue;`

---

## Need More Help?

📖 See README.md for full documentation
🐛 Issues? Check Troubleshooting section in README
🔧 Customize? See Customization section in README

---

**Happy Building! 🚀**
