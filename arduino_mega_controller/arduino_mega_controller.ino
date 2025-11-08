/*
 * Arduino Mega Smart Home Controller
 *
 * This sketch handles all sensors and actuators for the smart home system.
 * Communicates with ESP32 via Serial using JSON protocol.
 *
 * Hardware Configuration:
 * - DHT22: Pin 2
 * - PIR Sensors: Pins 3, 4
 * - LDR (Light Sensor): A0
 * - Relays (4x): Pins 5, 6, 7, 8
 * - LEDs (3x): Pins 9, 10, 11
 * - Servo (Door Lock): Pin 12
 * - Buzzer: Pin 13
 * - Keypad (4x3): Pins 22-28
 *
 * Serial Protocol:
 * - Baud: 9600
 * - Format: JSON strings
 * - Sends sensor data every 2 seconds
 * - Receives actuator commands
 */

#include <DHT.h>
#include <Servo.h>
#include <ArduinoJson.h>
#include <Keypad.h>

// ===== Pin Definitions =====
// Sensors
#define DHT_PIN 2
#define PIR1_PIN 3
#define PIR2_PIN 4
#define LDR_PIN A0

// Actuators
#define RELAY1_PIN 5
#define RELAY2_PIN 6
#define RELAY3_PIN 7
#define RELAY4_PIN 8

#define LED1_PIN 9
#define LED2_PIN 10
#define LED3_PIN 11

#define SERVO_PIN 12
#define BUZZER_PIN 13

// ===== DHT22 Configuration =====
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);

// ===== Servo Configuration =====
Servo doorLock;
int servoPosition = 0;  // 0 = locked, 90 = unlocked

// ===== Keypad Configuration =====
const byte ROWS = 4;
const byte COLS = 3;
char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

byte rowPins[ROWS] = {22, 23, 24, 25};
byte colPins[COLS] = {26, 27, 28};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ===== State Variables =====
float temperature = 0.0;
float humidity = 0.0;
int lightLevel = 0;
bool motion1 = false;
bool motion2 = false;

bool relay1State = false;
bool relay2State = false;
bool relay3State = false;
bool relay4State = false;

bool led1State = false;
bool led2State = false;
bool led3State = false;

bool buzzerState = false;

String keypadInput = "";
const String correctPin = "1234";

// ===== Timing Variables =====
unsigned long lastSensorRead = 0;
unsigned long lastDataSend = 0;
const long sensorInterval = 1000;   // Read sensors every 1 second
const long sendInterval = 2000;      // Send data every 2 seconds

String serialBuffer = "";

void setup() {
  // Initialize Serial communication
  Serial.begin(9600);
  Serial.println("Arduino Mega Smart Home Controller Starting...");

  // Initialize DHT sensor
  dht.begin();

  // Initialize sensor pins
  pinMode(PIR1_PIN, INPUT);
  pinMode(PIR2_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  // Initialize actuator pins
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  pinMode(RELAY4_PIN, OUTPUT);

  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);

  pinMode(BUZZER_PIN, OUTPUT);

  // Initialize all actuators to OFF state
  digitalWrite(RELAY1_PIN, LOW);
  digitalWrite(RELAY2_PIN, LOW);
  digitalWrite(RELAY3_PIN, LOW);
  digitalWrite(RELAY4_PIN, LOW);

  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  digitalWrite(LED3_PIN, LOW);

  digitalWrite(BUZZER_PIN, LOW);

  // Initialize servo
  doorLock.attach(SERVO_PIN);
  doorLock.write(0);  // Start locked

  Serial.println("Initialization complete!");
  Serial.println("Ready to receive commands...");
}

void loop() {
  unsigned long currentMillis = millis();

  // Read sensors periodically
  if (currentMillis - lastSensorRead >= sensorInterval) {
    lastSensorRead = currentMillis;
    readSensors();
  }

  // Send sensor data periodically
  if (currentMillis - lastDataSend >= sendInterval) {
    lastDataSend = currentMillis;
    sendSensorData();
  }

  // Check for keypad input
  checkKeypad();

  // Check for commands from ESP32
  readCommands();
}

void readSensors() {
  // Read DHT22 sensor
  float tempReading = dht.readTemperature();
  float humReading = dht.readHumidity();

  // Only update if valid readings
  if (!isnan(tempReading)) {
    temperature = tempReading;
  }
  if (!isnan(humReading)) {
    humidity = humReading;
  }

  // Read PIR sensors
  motion1 = digitalRead(PIR1_PIN);
  motion2 = digitalRead(PIR2_PIN);

  // Read LDR (light sensor)
  lightLevel = analogRead(LDR_PIN);

  // Auto-control: Turn on LED1 if it's dark
  if (lightLevel < 300 && !led1State) {
    led1State = true;
    digitalWrite(LED1_PIN, HIGH);
  } else if (lightLevel >= 300 && led1State) {
    led1State = false;
    digitalWrite(LED1_PIN, LOW);
  }

  // Auto-control: Activate buzzer if motion detected
  if (motion1 || motion2) {
    if (!buzzerState) {
      buzzerState = true;
      digitalWrite(BUZZER_PIN, HIGH);
      delay(100);
      digitalWrite(BUZZER_PIN, LOW);
      buzzerState = false;
    }
  }
}

void sendSensorData() {
  StaticJsonDocument<512> doc;

  // Add sensor readings
  doc["temp"] = round(temperature * 10) / 10.0;
  doc["humidity"] = round(humidity * 10) / 10.0;
  doc["light"] = lightLevel;
  doc["motion1"] = motion1;
  doc["motion2"] = motion2;

  // Add actuator states
  doc["relay1"] = relay1State;
  doc["relay2"] = relay2State;
  doc["relay3"] = relay3State;
  doc["relay4"] = relay4State;

  doc["led1"] = led1State;
  doc["led2"] = led2State;
  doc["led3"] = led3State;

  doc["servo"] = servoPosition;
  doc["buzzer"] = buzzerState;

  // Add timestamp
  doc["uptime"] = millis() / 1000;

  // Serialize and send
  char buffer[512];
  serializeJson(doc, buffer);
  Serial.println(buffer);
}

void readCommands() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n') {
      if (serialBuffer.length() > 0) {
        processCommand(serialBuffer);
        serialBuffer = "";
      }
    } else if (c != '\r') {
      serialBuffer += c;
    }

    // Prevent buffer overflow
    if (serialBuffer.length() > 1024) {
      serialBuffer = "";
    }
  }
}

void processCommand(String command) {
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, command);

  if (error) {
    Serial.print("{\"error\":\"Invalid JSON: ");
    Serial.print(error.c_str());
    Serial.println("\"}");
    return;
  }

  // Process relay commands
  if (doc.containsKey("relay1")) {
    relay1State = doc["relay1"];
    digitalWrite(RELAY1_PIN, relay1State ? HIGH : LOW);
  }
  if (doc.containsKey("relay2")) {
    relay2State = doc["relay2"];
    digitalWrite(RELAY2_PIN, relay2State ? HIGH : LOW);
  }
  if (doc.containsKey("relay3")) {
    relay3State = doc["relay3"];
    digitalWrite(RELAY3_PIN, relay3State ? HIGH : LOW);
  }
  if (doc.containsKey("relay4")) {
    relay4State = doc["relay4"];
    digitalWrite(RELAY4_PIN, relay4State ? HIGH : LOW);
  }

  // Process LED commands
  if (doc.containsKey("led1")) {
    led1State = doc["led1"];
    digitalWrite(LED1_PIN, led1State ? HIGH : LOW);
  }
  if (doc.containsKey("led2")) {
    led2State = doc["led2"];
    digitalWrite(LED2_PIN, led2State ? HIGH : LOW);
  }
  if (doc.containsKey("led3")) {
    led3State = doc["led3"];
    digitalWrite(LED3_PIN, led3State ? HIGH : LOW);
  }

  // Process servo command
  if (doc.containsKey("servo")) {
    servoPosition = doc["servo"];
    servoPosition = constrain(servoPosition, 0, 180);
    doorLock.write(servoPosition);
  }

  // Process buzzer command
  if (doc.containsKey("buzzer")) {
    buzzerState = doc["buzzer"];
    digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
  }

  // Process all relays command
  if (doc.containsKey("allRelays")) {
    bool state = doc["allRelays"];
    relay1State = relay2State = relay3State = relay4State = state;
    digitalWrite(RELAY1_PIN, state ? HIGH : LOW);
    digitalWrite(RELAY2_PIN, state ? HIGH : LOW);
    digitalWrite(RELAY3_PIN, state ? HIGH : LOW);
    digitalWrite(RELAY4_PIN, state ? HIGH : LOW);
  }

  // Process all LEDs command
  if (doc.containsKey("allLEDs")) {
    bool state = doc["allLEDs"];
    led1State = led2State = led3State = state;
    digitalWrite(LED1_PIN, state ? HIGH : LOW);
    digitalWrite(LED2_PIN, state ? HIGH : LOW);
    digitalWrite(LED3_PIN, state ? HIGH : LOW);
  }

  // Send acknowledgment
  sendSensorData();
}

void checkKeypad() {
  char key = keypad.getKey();

  if (key) {
    Serial.print("{\"keypad\":\"");
    Serial.print(key);
    Serial.println("\"}");

    if (key == '#') {
      // Check PIN
      if (keypadInput == correctPin) {
        // Correct PIN - unlock door
        servoPosition = 90;
        doorLock.write(servoPosition);

        // Blink LED2 to indicate success
        for (int i = 0; i < 3; i++) {
          digitalWrite(LED2_PIN, HIGH);
          delay(200);
          digitalWrite(LED2_PIN, LOW);
          delay(200);
        }

        Serial.println("{\"keypad_status\":\"unlocked\"}");
      } else {
        // Incorrect PIN - sound buzzer
        digitalWrite(BUZZER_PIN, HIGH);
        delay(1000);
        digitalWrite(BUZZER_PIN, LOW);

        Serial.println("{\"keypad_status\":\"incorrect_pin\"}");
      }
      keypadInput = "";
    } else if (key == '*') {
      // Clear input
      keypadInput = "";
      Serial.println("{\"keypad_status\":\"cleared\"}");
    } else {
      // Add digit to input
      keypadInput += key;
      if (keypadInput.length() > 8) {
        keypadInput = "";  // Prevent overflow
      }
    }
  }
}
