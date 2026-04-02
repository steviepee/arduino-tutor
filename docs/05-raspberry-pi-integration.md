# Raspberry Pi ↔ Controllino Integration

The most common setup: RPi as the "brain" or gateway, Controllino as the I/O workhorse.

> **Action needed:** Identify your RPi model: run `cat /proc/device-tree/model` on the Pi. Also confirm whether it's running Raspberry Pi OS (Bullseye/Bookworm) — some GPIO library syntax differs by version.

---

## Architecture Options

| Method | When to Use |
|---|---|
| USB Serial | Simplest. RPi is host, Controllino appears as `/dev/ttyACM0` or `/dev/ttyUSB0` |
| UART (hardware serial) | Direct serial without USB — needs 3.3V/5V level shifting |
| I2C | Short distance, multiple devices on two wires |
| SPI | High-speed, point-to-point |
| MQTT over Ethernet/WiFi | RPi runs broker, Controllino publishes/subscribes (needs Ethernet shield or WiFi module) |

**For most haunted house setups: USB Serial or UART.**

---

## USB Serial (Easiest)

Plug Controllino USB into RPi USB port.

**Controllino side:**
```cpp
void setup() {
  Serial.begin(115200);
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    // parse command
  }
  // send data
  Serial.println("STATUS:OK");
}
```

**Raspberry Pi side (Python):**
```python
import serial
import time

ser = serial.Serial('/dev/ttyACM0', 115200, timeout=1)
time.sleep(2)  # wait for Arduino reset after serial connect

ser.write(b'FOG_ON\n')

while True:
    if ser.in_waiting:
        line = ser.readline().decode('utf-8').strip()
        print(f"Arduino: {line}")
```

Find the port: `ls /dev/tty*` before and after plugging in — the new one is your Controllino.

---

## UART (Direct Serial, No USB)

Connect TX→RX and RX→TX between the boards. **Critical: level shift the signals.**

Controllino MAXI/MEGA TX/RX is 5V logic. RPi GPIO is 3.3V. Use:
- A level shifter module (SparkFun BOB-12009, Adafruit 757, etc.)
- Or a simple resistor voltage divider for TX→RX direction only

**Wiring with level shifter:**
```
Controllino TX → LevelShifter HV1 → LevelShifter LV1 → RPi GPIO 15 (RX)
Controllino RX ← LevelShifter HV2 ← LevelShifter LV2 ← RPi GPIO 14 (TX)
Controllino GND → LevelShifter GND ← RPi GND
Controllino 5V → LevelShifter HV
RPi 3.3V → LevelShifter LV
```

**RPi UART setup:**
```bash
# Enable UART in /boot/config.txt (or /boot/firmware/config.txt on Bookworm)
# Add: enable_uart=1
# Disable serial console: remove "console=serial0,115200" from /boot/cmdline.txt

# Port is /dev/ttyAMA0 (or /dev/ttyS0 on RPi 3+)
```

**RPi Python:**
```python
ser = serial.Serial('/dev/ttyAMA0', 115200, timeout=1)
```

---

## I2C Between RPi and Controllino

Controllino as I2C slave, RPi as master.

**Controllino side:**
```cpp
#include <Wire.h>

volatile uint8_t receivedCmd = 0;
uint8_t reportValue = 42;

void receiveEvent(int count) {
  while (Wire.available()) {
    receivedCmd = Wire.read();
  }
}

void requestEvent() {
  Wire.write(reportValue);
}

void setup() {
  Wire.begin(8);  // I2C address 8
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
}

void loop() {
  if (receivedCmd == 1) { digitalWrite(CONTROLLINO_R0, HIGH); }
  if (receivedCmd == 0) { digitalWrite(CONTROLLINO_R0, LOW); }
}
```

**RPi Python (smbus2):**
```python
from smbus2 import SMBus
import time

bus = SMBus(1)  # I2C bus 1 (/dev/i2c-1)
ADDR = 8

bus.write_byte(ADDR, 1)    # send command 1
time.sleep(0.1)
value = bus.read_byte(ADDR)  # read response
print(f"Got: {value}")
```

**Level shifting required:** Same 5V/3.3V issue applies. SDA and SCL need pull-ups to their respective supply voltages through the level shifter.

---

## MQTT (Network-Based)

Best for distributed setups where RPi and Controllino aren't physically close.

**RPi — run Mosquitto broker:**
```bash
sudo apt install mosquitto mosquitto-clients
sudo systemctl enable mosquitto
```

**Controllino — needs Ethernet shield (W5100/W5500):**
```cpp
#include <Ethernet.h>
#include <PubSubClient.h>

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress brokerIP(192, 168, 1, 100);  // RPi's IP

EthernetClient ethClient;
PubSubClient mqtt(ethClient);

void callback(char* topic, byte* payload, unsigned int length) {
  // convert payload to string
  char msg[length + 1];
  memcpy(msg, payload, length);
  msg[length] = '\0';

  if (strcmp(topic, "haunt/fog") == 0) {
    if (strcmp(msg, "ON") == 0)  digitalWrite(CONTROLLINO_R0, HIGH);
    if (strcmp(msg, "OFF") == 0) digitalWrite(CONTROLLINO_R0, LOW);
  }
}

void setup() {
  Ethernet.begin(mac);
  mqtt.setServer(brokerIP, 1883);
  mqtt.setCallback(callback);
}

void loop() {
  if (!mqtt.connected()) {
    mqtt.connect("controllino");
    mqtt.subscribe("haunt/#");  // subscribe to all haunt/ topics
  }
  mqtt.loop();

  // Publish sensor data
  mqtt.publish("haunt/pir", "1");
}
```

**RPi Python (paho-mqtt):**
```python
import paho.mqtt.client as mqtt

client = mqtt.Client()
client.connect("localhost", 1883)

client.publish("haunt/fog", "ON")

def on_message(client, userdata, msg):
    print(f"{msg.topic}: {msg.payload.decode()}")

client.on_message = on_message
client.subscribe("haunt/#")
client.loop_forever()
```

---

## Choosing a Method

For a haunted house with a single RPi and one or two Controllinos:
- **USB Serial** is simplest to debug and set up
- **UART** if you need USB for something else
- **MQTT** if you have multiple rooms on a network and want a clean publish/subscribe architecture

Node-RED on the RPi is worth knowing — it's a visual programming environment that can receive MQTT messages and trigger HTTP calls, GPIO, database writes, etc. without Python code.
