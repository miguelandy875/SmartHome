/*
 * ESP32 MQTT Bridge
 *
 * This sketch connects ESP32 to WiFi and MQTT broker,
 * acts as a bridge between Arduino Mega (via Serial2) and MQTT broker
 *
 * Hardware:
 * - ESP32 Dev Board
 * - Serial2: RX=GPIO16, TX=GPIO17 (connected to Arduino Mega)
 *
 * MQTT Topics:
 * - home/status: Publishes sensor data from Mega
 * - home/command: Receives commands for actuators
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// WiFi Configuration
const char* ssid = "Wokwi-GUEST";           // Default Wokwi WiFi
const char* password = "";                   // No password for Wokwi

// MQTT Configuration
const char* mqtt_server = "test.mosquitto.org";  // Public MQTT broker
const int mqtt_port = 1883;
const char* mqtt_client_id = "ESP32_SmartHome";
const char* topic_status = "home/status";
const char* topic_command = "home/command";

// Serial2 Configuration for Mega communication
#define RX_PIN 16
#define TX_PIN 17
#define SERIAL_BAUD 9600

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Buffers
String serialBuffer = "";
unsigned long lastReconnectAttempt = 0;
unsigned long lastHeartbeat = 0;
const long reconnectInterval = 5000;
const long heartbeatInterval = 30000;

void setup() {
  // Initialize Serial for debugging
  Serial.begin(115200);
  delay(100);
  Serial.println("\n\n=== ESP32 MQTT Bridge Starting ===");

  // Initialize Serial2 for Arduino Mega communication
  Serial2.begin(SERIAL_BAUD, SERIAL_8N1, RX_PIN, TX_PIN);
  Serial.println("Serial2 initialized (RX=GPIO16, TX=GPIO17)");

  // Connect to WiFi
  setupWiFi();

  // Configure MQTT
  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setKeepAlive(60);
  mqttClient.setSocketTimeout(30);

  Serial.println("Setup complete!");
}

void loop() {
  // Maintain MQTT connection
  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > reconnectInterval) {
      lastReconnectAttempt = now;
      if (reconnectMQTT()) {
        lastReconnectAttempt = 0;
      }
    }
  } else {
    mqttClient.loop();
  }

  // Read data from Arduino Mega via Serial2
  readFromMega();

  // Send periodic heartbeat
  sendHeartbeat();
}

void setupWiFi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
  }
}

boolean reconnectMQTT() {
  Serial.print("Attempting MQTT connection to ");
  Serial.print(mqtt_server);
  Serial.print("...");

  if (mqttClient.connect(mqtt_client_id)) {
    Serial.println("connected!");

    // Subscribe to command topic
    mqttClient.subscribe(topic_command);
    Serial.print("Subscribed to: ");
    Serial.println(topic_command);

    // Publish connection message
    StaticJsonDocument<200> doc;
    doc["status"] = "online";
    doc["device"] = "ESP32_Bridge";
    doc["ip"] = WiFi.localIP().toString();

    char buffer[200];
    serializeJson(doc, buffer);
    mqttClient.publish(topic_status, buffer);

    return true;
  } else {
    Serial.print("failed, rc=");
    Serial.print(mqttClient.state());
    Serial.println(" will retry in 5 seconds");
    return false;
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("MQTT message received on topic: ");
  Serial.println(topic);

  // Convert payload to string
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("Payload: ");
  Serial.println(message);

  // Validate JSON
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, message);

  if (error) {
    Serial.print("JSON parsing failed: ");
    Serial.println(error.c_str());
    return;
  }

  // Forward command to Arduino Mega via Serial2
  Serial2.println(message);
  Serial.println("Command forwarded to Mega");
}

void readFromMega() {
  while (Serial2.available()) {
    char c = Serial2.read();

    if (c == '\n') {
      // Complete message received
      if (serialBuffer.length() > 0) {
        processMessageFromMega(serialBuffer);
        serialBuffer = "";
      }
    } else if (c != '\r') {
      serialBuffer += c;
    }

    // Prevent buffer overflow
    if (serialBuffer.length() > 1024) {
      Serial.println("Serial buffer overflow, clearing...");
      serialBuffer = "";
    }
  }
}

void processMessageFromMega(String message) {
  Serial.print("Message from Mega: ");
  Serial.println(message);

  // Validate JSON
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, message);

  if (error) {
    Serial.print("Invalid JSON from Mega: ");
    Serial.println(error.c_str());
    return;
  }

  // Forward to MQTT if connected
  if (mqttClient.connected()) {
    char buffer[512];
    serializeJson(doc, buffer);

    if (mqttClient.publish(topic_status, buffer)) {
      Serial.println("Published to MQTT successfully");
    } else {
      Serial.println("MQTT publish failed");
    }
  } else {
    Serial.println("MQTT not connected, message not published");
  }
}

void sendHeartbeat() {
  unsigned long now = millis();
  if (now - lastHeartbeat > heartbeatInterval) {
    lastHeartbeat = now;

    if (mqttClient.connected()) {
      StaticJsonDocument<200> doc;
      doc["heartbeat"] = true;
      doc["uptime"] = millis() / 1000;
      doc["wifi_rssi"] = WiFi.RSSI();
      doc["free_heap"] = ESP.getFreeHeap();

      char buffer[200];
      serializeJson(doc, buffer);
      mqttClient.publish("home/heartbeat", buffer);

      Serial.println("Heartbeat sent");
    }
  }
}
