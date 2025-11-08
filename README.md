# Smart Home System - Wokwi Edition

A comprehensive IoT smart home system using ESP32, Arduino Mega, and React web dashboard with real-time MQTT communication.

## Project Overview

This smart home system demonstrates a scalable IoT architecture with:
- **ESP32**: WiFi connectivity and MQTT bridge
- **Arduino Mega**: Sensor reading and actuator control
- **React Dashboard**: Real-time web interface
- **MQTT Protocol**: Reliable pub/sub messaging

### Architecture

```
┌─────────────────┐         ┌──────────────┐         ┌─────────────┐
│  Arduino Mega   │◄───────►│    ESP32     │◄───────►│    MQTT     │
│   (Sensors &    │  Serial │   (WiFi &    │  WiFi   │   Broker    │
│   Actuators)    │  9600   │    Bridge)   │         │             │
└─────────────────┘         └──────────────┘         └──────┬──────┘
                                                             │
                                                             ▼
                                                    ┌─────────────────┐
                                                    │  React Web App  │
                                                    │   (Dashboard)   │
                                                    └─────────────────┘
```

## Hardware Components

### ESP32 Dev Board
- WiFi connectivity
- MQTT client
- Serial bridge (RX=GPIO16, TX=GPIO17)

### Arduino Mega Sensors & Actuators
| Component         | Pin(s)  | Description               |
|-------------------|---------|---------------------------|
| DHT22             | 2       | Temperature & Humidity    |
| PIR Sensor 1      | 3       | Motion detection (zone 1) |
| PIR Sensor 2      | 4       | Motion detection (zone 2) |
| LDR               | A0      | Light level sensor        |
| Relay 1-4         | 5-8     | AC appliance control      |
| LED 1 (Red)       | 9       | Status indicator          |
| LED 2 (Green)     | 10      | Status indicator          |
| LED 3 (Blue)      | 11      | Status indicator          |
| Servo Motor       | 12      | Door lock mechanism       |
| Buzzer            | 13      | Alarm/notification        |
| 4x3 Keypad        | 22-28   | PIN entry (rows + cols)   |

## Features

### Monitoring
- Real-time temperature and humidity tracking
- Dual-zone motion detection
- Ambient light level monitoring
- System uptime and status

### Control
- 4 relay outputs for appliances
- 3 RGB status LEDs
- Servo-controlled door lock (0° = locked, 90° = unlocked)
- Buzzer for alerts
- Keypad authentication (default PIN: 1234)

### Automation
- Auto-light control based on ambient light
- Motion-triggered buzzer alerts
- Real-time dashboard updates

## Communication Protocol

### Serial Communication (ESP32 ↔ Arduino Mega)
- **Baud Rate**: 9600 bps
- **Format**: JSON strings
- **Direction**: Bidirectional

#### Mega → ESP32 (Sensor Data)
```json
{
  "temp": 25.6,
  "humidity": 60.0,
  "light": 450,
  "motion1": true,
  "motion2": false,
  "relay1": false,
  "relay2": true,
  "relay3": false,
  "relay4": false,
  "led1": true,
  "led2": false,
  "led3": false,
  "servo": 0,
  "uptime": 1234
}
```

#### ESP32 → Mega (Commands)
```json
{
  "relay1": true,
  "led2": false,
  "servo": 90,
  "buzzer": true
}
```

### MQTT Topics

| Topic           | Direction       | Purpose              |
|-----------------|-----------------|----------------------|
| `home/status`   | ESP32 → Broker  | Sensor data updates  |
| `home/command`  | Broker → ESP32  | Actuator commands    |
| `home/heartbeat`| ESP32 → Broker  | System health check  |

## Setup Instructions

### 1. Wokwi Simulation Setup

#### Option A: Separate Projects (Recommended)

1. **Create ESP32 Project**:
   - Go to [Wokwi](https://wokwi.com)
   - Create new ESP32 project
   - Upload files from `esp32_mqtt_bridge/`:
     - `esp32_mqtt_bridge.ino`
     - `diagram.json`
     - `libraries.txt`
     - `wokwi.toml`
   - Compile and run

2. **Create Arduino Mega Project**:
   - Create new Arduino Mega project
   - Upload files from `arduino_mega_controller/`:
     - `arduino_mega_controller.ino`
     - `diagram.json`
     - `libraries.txt`
   - Compile and run

3. **Connect the Projects**:
   - In Wokwi, you can simulate serial communication by observing Serial Monitor outputs
   - For full integration, run both simulations and manually verify data flow

#### Option B: Combined Simulation

Create a custom Wokwi project with both boards:
1. Add ESP32 Dev Board
2. Add Arduino Mega
3. Connect serial pins:
   - ESP32 GPIO17 (TX2) → Mega RX1
   - ESP32 GPIO16 (RX2) → Mega TX1
4. Add all sensors/actuators to Mega as per diagram.json

### 2. MQTT Broker Configuration

**For Testing (Public Broker)**:
- Broker: `test.mosquitto.org`
- Port: 1883 (MQTT), 8080 (WebSocket)
- No authentication required

**For Production (Local Broker)**:
1. Install Mosquitto:
   ```bash
   # Ubuntu/Debian
   sudo apt-get install mosquitto mosquitto-clients

   # macOS
   brew install mosquitto
   ```

2. Configure broker:
   ```bash
   # Edit /etc/mosquitto/mosquitto.conf
   listener 1883
   listener 8080
   protocol websockets
   allow_anonymous true
   ```

3. Start broker:
   ```bash
   sudo systemctl start mosquitto
   ```

4. Update ESP32 and React code with your broker IP address

### 3. React Dashboard Setup

1. **Install Dependencies**:
   ```bash
   cd web_dashboard
   npm install
   ```

2. **Configure MQTT Broker**:
   - Edit `src/App.js`
   - Update `MQTT_BROKER` constant with your broker's WebSocket URL
   - Example: `ws://your-broker-ip:8080`

3. **Start Development Server**:
   ```bash
   npm start
   ```
   - Opens at `http://localhost:3000`
   - Auto-reloads on code changes

4. **Build for Production**:
   ```bash
   npm run build
   ```
   - Creates optimized build in `build/` folder
   - Deploy to any static hosting service

## Testing & Validation

### Step-by-Step Testing

1. **ESP32 Connection Test**:
   - Open Serial Monitor (115200 baud)
   - Verify WiFi connection success
   - Confirm MQTT broker connection
   - Check for "Connected!" message

2. **Arduino Mega Sensor Test**:
   - Open Serial Monitor (9600 baud)
   - Verify sensor JSON output every 2 seconds
   - Check all sensor readings are valid

3. **Serial Bridge Test**:
   - Run both ESP32 and Mega
   - Confirm ESP32 receives Mega's JSON data
   - Verify MQTT publish success messages

4. **Dashboard Test**:
   - Open React dashboard
   - Verify connection status shows "Connected"
   - Check sensor values update in real-time
   - Test actuator controls (relays, LEDs, servo)

5. **End-to-End Test**:
   - Send command from dashboard
   - Verify MQTT message received by ESP32
   - Confirm ESP32 forwards to Mega
   - Check actuator responds correctly
   - Verify state update returns to dashboard

### Expected Behaviors

| Action                     | Expected Result                              |
|----------------------------|----------------------------------------------|
| Mega powers up             | JSON output every 2 seconds                  |
| ESP32 connects to WiFi     | "WiFi connected!" in Serial                  |
| ESP32 connects to MQTT     | "Connected!" and subscription confirmation   |
| Motion detected            | Buzzer beeps briefly, motion1/2 = true       |
| Light level < 300          | LED1 auto-turns on                           |
| Dashboard button clicked   | Actuator responds within 1 second            |
| Enter PIN "1234#" on keypad| Servo unlocks (90°), LED2 blinks 3 times     |
| Enter wrong PIN            | Buzzer sounds for 1 second                   |
| Network disconnects        | ESP32 auto-reconnects within 5 seconds       |

## Troubleshooting

### ESP32 Issues

**WiFi Not Connecting**:
- Verify SSID/password in code
- For Wokwi: Use "Wokwi-GUEST" with no password
- Check WiFi signal strength

**MQTT Connection Fails**:
- Verify broker address and port
- Test broker with: `mosquitto_sub -h test.mosquitto.org -t home/#`
- Check firewall settings

**Serial2 Not Working**:
- Verify RX=GPIO16, TX=GPIO17 in code
- Check physical connections (if using hardware)
- Ensure baud rate matches Mega (9600)

### Arduino Mega Issues

**No Sensor Readings**:
- Check DHT22 connections (VCC, GND, Data)
- Verify DHT library is installed
- Test with example sketches first

**JSON Parse Errors**:
- Increase ArduinoJson buffer size if needed
- Check for serial buffer overflow
- Verify JSON format with online validator

**Actuators Not Responding**:
- Verify pin assignments match diagram
- Check power supply (relays need external power)
- Test actuators individually with simple sketch

### Dashboard Issues

**Not Connecting to MQTT**:
- Verify broker WebSocket port (usually 8080)
- Check browser console for errors
- Test broker with MQTT.fx or similar tool

**No Real-Time Updates**:
- Verify subscription to correct topic
- Check MQTT broker logs
- Ensure ESP32 is publishing data

## Customization

### Change MQTT Topics
Edit in all three places:
- ESP32: `topic_status`, `topic_command`
- React: `TOPIC_STATUS`, `TOPIC_COMMAND`

### Add New Sensors
1. Wire sensor to Arduino Mega
2. Add reading code in `readSensors()`
3. Add to JSON output in `sendSensorData()`
4. Update React dashboard to display value

### Add New Actuators
1. Wire actuator to Arduino Mega
2. Add control code in `processCommand()`
3. Add control button to React dashboard

### Change Keypad PIN
Edit `correctPin` constant in Arduino Mega code:
```cpp
const String correctPin = "1234";  // Change to your PIN
```

## Security Considerations

- Default implementation uses no authentication (for testing only)
- For production:
  - Enable MQTT authentication (username/password)
  - Use TLS/SSL encryption
  - Change default keypad PIN
  - Implement rate limiting
  - Add input validation

## Project Structure

```
SmartHome/
├── esp32_mqtt_bridge/
│   ├── esp32_mqtt_bridge.ino    # ESP32 main sketch
│   ├── diagram.json             # Wokwi hardware diagram
│   ├── libraries.txt            # Required libraries
│   └── wokwi.toml              # Wokwi configuration
├── arduino_mega_controller/
│   ├── arduino_mega_controller.ino  # Mega main sketch
│   ├── diagram.json                 # Wokwi hardware diagram
│   └── libraries.txt                # Required libraries
├── web_dashboard/
│   ├── public/
│   │   └── index.html          # HTML template
│   ├── src/
│   │   ├── App.js              # Main React component
│   │   ├── App.css             # Styling
│   │   ├── index.js            # React entry point
│   │   └── index.css           # Global styles
│   └── package.json            # Node dependencies
└── README.md                   # This file
```

## Dependencies

### ESP32
- WiFi (built-in)
- PubSubClient (MQTT)
- ArduinoJson

### Arduino Mega
- DHT sensor library
- ArduinoJson
- Keypad
- Servo (built-in)

### React Dashboard
- React 18.2+
- mqtt 5.3+
- react-scripts 5.0+

## Performance Specs

- **Sensor Update Rate**: 2 seconds
- **MQTT Publish Rate**: 2 seconds
- **Serial Baud Rate**: 9600 bps
- **Dashboard Update Latency**: <500ms (typical)
- **ESP32 Reconnect Time**: 5 seconds
- **Memory Usage** (approximate):
  - ESP32: ~40KB RAM
  - Arduino Mega: ~15KB RAM

## Future Enhancements

- [ ] Add voice control integration (Alexa/Google Home)
- [ ] Implement data logging to SD card
- [ ] Add mobile app (React Native)
- [ ] Weather API integration
- [ ] Energy monitoring
- [ ] Scheduled automation rules
- [ ] Multi-user authentication
- [ ] Push notifications
- [ ] Historical data charts

## Contributing

Contributions are welcome! Please:
1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## License

This project is open-source and available under the MIT License.

## Support

For issues, questions, or suggestions:
- Open an issue on GitHub
- Check Wokwi documentation: https://docs.wokwi.com
- MQTT.org for protocol details: https://mqtt.org

## Acknowledgments

- Wokwi for excellent simulation platform
- Eclipse Mosquitto for MQTT broker
- Arduino and ESP32 communities
- React team for the web framework

---

**Built with ❤️ for IoT enthusiasts and learners**
