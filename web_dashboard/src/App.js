import React, { useState, useEffect } from 'react';
import mqtt from 'mqtt';
import './App.css';

function App() {
  const [connected, setConnected] = useState(false);
  const [sensorData, setSensorData] = useState({
    temp: 0,
    humidity: 0,
    light: 0,
    motion1: false,
    motion2: false,
    relay1: false,
    relay2: false,
    relay3: false,
    relay4: false,
    led1: false,
    led2: false,
    led3: false,
    servo: 0,
    uptime: 0
  });

  const [client, setClient] = useState(null);

  // MQTT Configuration
  const MQTT_BROKER = 'ws://test.mosquitto.org:8080'; // WebSocket endpoint
  const TOPIC_STATUS = 'home/status';
  const TOPIC_COMMAND = 'home/command';

  useEffect(() => {
    // Connect to MQTT broker
    const mqttClient = mqtt.connect(MQTT_BROKER, {
      clientId: 'web_dashboard_' + Math.random().toString(16).substr(2, 8),
      clean: true,
      reconnectPeriod: 5000
    });

    mqttClient.on('connect', () => {
      console.log('Connected to MQTT broker');
      setConnected(true);

      // Subscribe to status topic
      mqttClient.subscribe(TOPIC_STATUS, (err) => {
        if (err) {
          console.error('Subscription error:', err);
        } else {
          console.log('Subscribed to', TOPIC_STATUS);
        }
      });
    });

    mqttClient.on('message', (topic, message) => {
      if (topic === TOPIC_STATUS) {
        try {
          const data = JSON.parse(message.toString());
          setSensorData(prevData => ({ ...prevData, ...data }));
        } catch (error) {
          console.error('Error parsing message:', error);
        }
      }
    });

    mqttClient.on('error', (error) => {
      console.error('MQTT error:', error);
      setConnected(false);
    });

    mqttClient.on('close', () => {
      console.log('MQTT connection closed');
      setConnected(false);
    });

    setClient(mqttClient);

    return () => {
      if (mqttClient) {
        mqttClient.end();
      }
    };
  }, []);

  const sendCommand = (command) => {
    if (client && connected) {
      client.publish(TOPIC_COMMAND, JSON.stringify(command));
      console.log('Command sent:', command);
    }
  };

  const toggleRelay = (relayNum) => {
    const key = `relay${relayNum}`;
    sendCommand({ [key]: !sensorData[key] });
  };

  const toggleLED = (ledNum) => {
    const key = `led${ledNum}`;
    sendCommand({ [key]: !sensorData[key] });
  };

  const setServoPosition = (position) => {
    sendCommand({ servo: position });
  };

  const toggleAllRelays = (state) => {
    sendCommand({ allRelays: state });
  };

  const toggleAllLEDs = (state) => {
    sendCommand({ allLEDs: state });
  };

  return (
    <div className="App">
      <header className="App-header">
        <h1>Smart Home Dashboard</h1>
        <div className={`connection-status ${connected ? 'connected' : 'disconnected'}`}>
          {connected ? '● Connected' : '○ Disconnected'}
        </div>
      </header>

      <div className="dashboard-container">
        {/* Sensor Data Section */}
        <section className="dashboard-section">
          <h2>Sensor Data</h2>
          <div className="sensor-grid">
            <div className="sensor-card">
              <h3>Temperature</h3>
              <div className="sensor-value">{sensorData.temp.toFixed(1)}°C</div>
            </div>
            <div className="sensor-card">
              <h3>Humidity</h3>
              <div className="sensor-value">{sensorData.humidity.toFixed(1)}%</div>
            </div>
            <div className="sensor-card">
              <h3>Light Level</h3>
              <div className="sensor-value">{sensorData.light}</div>
            </div>
            <div className="sensor-card">
              <h3>Motion 1</h3>
              <div className={`status-indicator ${sensorData.motion1 ? 'active' : ''}`}>
                {sensorData.motion1 ? 'Detected' : 'Clear'}
              </div>
            </div>
            <div className="sensor-card">
              <h3>Motion 2</h3>
              <div className={`status-indicator ${sensorData.motion2 ? 'active' : ''}`}>
                {sensorData.motion2 ? 'Detected' : 'Clear'}
              </div>
            </div>
            <div className="sensor-card">
              <h3>System Uptime</h3>
              <div className="sensor-value">{sensorData.uptime}s</div>
            </div>
          </div>
        </section>

        {/* Relay Controls */}
        <section className="dashboard-section">
          <h2>Relay Controls</h2>
          <div className="control-buttons">
            <button
              className={`control-button ${sensorData.relay1 ? 'active' : ''}`}
              onClick={() => toggleRelay(1)}
            >
              Relay 1: {sensorData.relay1 ? 'ON' : 'OFF'}
            </button>
            <button
              className={`control-button ${sensorData.relay2 ? 'active' : ''}`}
              onClick={() => toggleRelay(2)}
            >
              Relay 2: {sensorData.relay2 ? 'ON' : 'OFF'}
            </button>
            <button
              className={`control-button ${sensorData.relay3 ? 'active' : ''}`}
              onClick={() => toggleRelay(3)}
            >
              Relay 3: {sensorData.relay3 ? 'ON' : 'OFF'}
            </button>
            <button
              className={`control-button ${sensorData.relay4 ? 'active' : ''}`}
              onClick={() => toggleRelay(4)}
            >
              Relay 4: {sensorData.relay4 ? 'ON' : 'OFF'}
            </button>
          </div>
          <div className="control-buttons">
            <button className="control-button all-on" onClick={() => toggleAllRelays(true)}>
              All Relays ON
            </button>
            <button className="control-button all-off" onClick={() => toggleAllRelays(false)}>
              All Relays OFF
            </button>
          </div>
        </section>

        {/* LED Controls */}
        <section className="dashboard-section">
          <h2>LED Controls</h2>
          <div className="control-buttons">
            <button
              className={`control-button led-red ${sensorData.led1 ? 'active' : ''}`}
              onClick={() => toggleLED(1)}
            >
              LED 1 (Red): {sensorData.led1 ? 'ON' : 'OFF'}
            </button>
            <button
              className={`control-button led-green ${sensorData.led2 ? 'active' : ''}`}
              onClick={() => toggleLED(2)}
            >
              LED 2 (Green): {sensorData.led2 ? 'ON' : 'OFF'}
            </button>
            <button
              className={`control-button led-blue ${sensorData.led3 ? 'active' : ''}`}
              onClick={() => toggleLED(3)}
            >
              LED 3 (Blue): {sensorData.led3 ? 'ON' : 'OFF'}
            </button>
          </div>
          <div className="control-buttons">
            <button className="control-button all-on" onClick={() => toggleAllLEDs(true)}>
              All LEDs ON
            </button>
            <button className="control-button all-off" onClick={() => toggleAllLEDs(false)}>
              All LEDs OFF
            </button>
          </div>
        </section>

        {/* Servo Control */}
        <section className="dashboard-section">
          <h2>Door Lock (Servo)</h2>
          <div className="servo-control">
            <div className="servo-status">
              Current Position: {sensorData.servo}°
              <br />
              Status: {sensorData.servo === 0 ? 'Locked' : 'Unlocked'}
            </div>
            <div className="control-buttons">
              <button
                className="control-button"
                onClick={() => setServoPosition(0)}
              >
                Lock (0°)
              </button>
              <button
                className="control-button"
                onClick={() => setServoPosition(90)}
              >
                Unlock (90°)
              </button>
            </div>
          </div>
        </section>
      </div>
    </div>
  );
}

export default App;
