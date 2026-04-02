# Key Libraries

Libraries you're likely to encounter or need for this job.

Install via Arduino IDE (Tools → Manage Libraries) or arduino-cli:
```bash
arduino-cli lib install "LibraryName"
```

---

## Communication

### PubSubClient — MQTT
```cpp
#include <PubSubClient.h>
// Lightweight MQTT client. Works with any network Client (Ethernet, WiFi).
// Author: Nick O'Leary
// Install: "PubSubClient"
```

### ArduinoJson — JSON parsing/generation
```cpp
#include <ArduinoJson.h>

// Parse
JsonDocument doc;
deserializeJson(doc, inputString);
int val = doc["key"];

// Generate
JsonDocument out;
out["sensor"] = "pir";
out["state"] = true;
serializeJson(out, Serial);
// Install: "ArduinoJson"
```

### ModbusMaster — Modbus RTU client
```cpp
#include <ModbusMaster.h>
// Read/write Modbus registers over RS485.
// Install: "ModbusMaster"
```

### ArduinoModbus — Higher-level Modbus
```cpp
#include <ArduinoModbus.h>
// Wraps ArduinoRS485. Easier API than ModbusMaster.
// Install: "ArduinoModbus" (also installs ArduinoRS485)
```

---

## Sensors

### OneWire + DallasTemperature — DS18B20 temperature sensors
```cpp
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire oneWire(DATA_PIN);
DallasTemperature sensors(&oneWire);

void setup() { sensors.begin(); }

void loop() {
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);
}
// Install: "OneWire", "DallasTemperature"
```

### DHT — DHT11/DHT22 temp+humidity
```cpp
#include <DHT.h>

DHT dht(DATA_PIN, DHT22);

void setup() { dht.begin(); }

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
}
// Install: "DHT sensor library" by Adafruit
```

---

## Output Control

### Servo — RC servo motors
```cpp
#include <Servo.h>

Servo myServo;

void setup() {
  myServo.attach(9);  // PWM pin
}

void loop() {
  myServo.write(90);   // 0–180 degrees
}
// Built into Arduino — no install needed
```

### AccelStepper — Stepper motors with acceleration
```cpp
#include <AccelStepper.h>

AccelStepper stepper(AccelStepper::FULL4WIRE, 8, 10, 9, 11);

void setup() {
  stepper.setMaxSpeed(200);
  stepper.setAcceleration(100);
  stepper.moveTo(500);
}

void loop() {
  stepper.run();  // must be called every loop — non-blocking
}
// Install: "AccelStepper"
```

### TimerOne — Hardware timer interrupts
```cpp
#include <TimerOne.h>

void timerISR() {
  // fires every interval
}

void setup() {
  Timer1.initialize(500000);  // 500ms in microseconds
  Timer1.attachInterrupt(timerISR);
}
// Install: "TimerOne"
// Useful for precise periodic tasks independent of loop() timing
```

---

## Display

### LiquidCrystal_I2C — LCD via I2C backpack
```cpp
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // addr, cols, rows

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Hello");
}
// Install: "LiquidCrystal I2C" by Frank de Brabander
```

---

## Audio

### Adafruit Audio FX — for audio trigger boards (common in haunted houses)
```cpp
// The Adafruit Audio FX board accepts serial trigger commands
// It plays audio files from a microSD card

#include <SoftwareSerial.h>
SoftwareSerial audioSerial(10, 11);  // RX, TX

void playTrack(uint8_t trackNum) {
  audioSerial.write((uint8_t)0x00);
  audioSerial.write(trackNum);
}
// Install: "Adafruit Soundboard"
```

DFPlayer Mini is another common cheap audio board:
```cpp
#include <DFMiniMp3.h>
// Install: "DFMiniMp3"
```

---

## Utility

### EEPROM — Built-in, no install
```cpp
#include <EEPROM.h>
// Covered in 01-arduino-core-api.md
```

### FreeRTOS (for future complexity)
```cpp
// If you need true multitasking — multiple tasks running "simultaneously"
// Install: "FreeRTOS" by Richard Barry
// Steep learning curve — skip until you hit the limits of the state machine pattern
```
