# Controllino Reference

Controllino is an Arduino-compatible PLC (Programmable Logic Controller) in an industrial enclosure. It runs standard Arduino code but adds industrial I/O: 24V tolerant digital inputs/outputs, screw terminals, relay outputs, analog inputs, and more.

---

## Models Relevant to You

| Feature | MAXI | MEGA |
|---|---|---|
| MCU | ATmega2560 | ATmega2560 |
| SRAM | 8KB | 8KB |
| Flash | 256KB | 256KB |
| Digital Outputs | 12 (relay/transistor) | 19 (relay/transistor) |
| Digital Inputs | 12 | 18 |
| Analog Inputs | 12 (0–24V) | 12 (0–24V) |
| Relay Outputs | 6 | 8 |
| PWM Outputs | yes | yes |
| RS485 | yes | yes |
| RTC | yes | yes |
| Supply Voltage | 24V DC | 24V DC |

Both use the ATmega2560 — same chip as the Arduino Mega. Your code is fully portable between them.

> **Action needed:** Check the label on your physical board to confirm MAXI vs MEGA. It affects which pin aliases exist.

---

## Board Support Installation

In Arduino IDE:
1. File → Preferences → Additional Boards Manager URLs
2. Add: `https://raw.githubusercontent.com/CONTROLLINO-PLC/CONTROLLINO_Library/master/Boards/package_controllino_index.json`
3. Tools → Board → Boards Manager → search "Controllino" → Install
4. Select board: Tools → Board → Controllino MAXI (or MEGA)

Via arduino-cli:
```bash
arduino-cli config add board_manager.additional_urls \
  https://raw.githubusercontent.com/CONTROLLINO-PLC/CONTROLLINO_Library/master/Boards/package_ControllinoHardware_index.json

arduino-cli core update-index
arduino-cli core install controllino:avr
arduino-cli lib install "CONTROLLINO"

# FQBN for uploads (all lowercase):
# controllino:avr:controllino_maxi
# controllino:avr:controllino_mega
# controllino:avr:controllino_mini
# controllino:avr:controllino_maxi_automation
```

---

## Pin Naming

Controllino replaces Arduino pin numbers with named constants. Always use these — they map to the correct physical pins on the screw terminal:

```cpp
#include <Controllino.h>

// Digital Outputs (24V transistor or relay)
CONTROLLINO_D0  through  CONTROLLINO_D11   // MAXI
CONTROLLINO_D0  through  CONTROLLINO_D18   // MEGA

// Relay Outputs
CONTROLLINO_R0  through  CONTROLLINO_R5    // MAXI
CONTROLLINO_R0  through  CONTROLLINO_R7    // MEGA

// Digital Inputs (24V tolerant)
CONTROLLINO_I0  through  CONTROLLINO_I11   // MAXI

// Analog Inputs (0–24V, or 4–20mA with jumper)
CONTROLLINO_A0  through  CONTROLLINO_A9
CONTROLLINO_A10, CONTROLLINO_A11
```

---

## Basic Sketch Template

```cpp
#include <Controllino.h>

void setup() {
  Serial.begin(115200);

  // Configure outputs
  pinMode(CONTROLLINO_D0, OUTPUT);
  pinMode(CONTROLLINO_R0, OUTPUT);

  // Configure inputs
  pinMode(CONTROLLINO_I0, INPUT);
  pinMode(CONTROLLINO_A0, INPUT);

  Serial.println("Controllino ready");
}

void loop() {
  // Read digital input (24V = HIGH, 0V = LOW)
  int din = digitalRead(CONTROLLINO_I0);

  // Read analog input (returns 0–1023 for 0–24V)
  int ain = analogRead(CONTROLLINO_A0);
  float voltage = ain * (24.0 / 1023.0);  // scale to actual voltage

  // Control relay
  if (din == HIGH) {
    digitalWrite(CONTROLLINO_R0, HIGH);  // relay closed
  } else {
    digitalWrite(CONTROLLINO_R0, LOW);   // relay open
  }
}
```

---

## Relay Outputs

Relays are mechanical switches — they can switch higher voltages and currents than the MCU itself controls. Common use: switching 120/240VAC loads, or high-current 24VDC loads.

```cpp
digitalWrite(CONTROLLINO_R0, HIGH);  // Relay coil energized → contacts closed
digitalWrite(CONTROLLINO_R0, LOW);   // Relay coil off → contacts open
```

**Important:** Relays are slow (~10ms switching) and have a limited lifespan (~100,000 cycles for mechanical relays). Don't PWM a relay — use transistor outputs (D-series) for switching at speed.

---

## Analog Inputs

Controllino analog inputs accept 0–10V (or 0–20mA/4–20mA with onboard jumper).
The raw ADC value is 0–1023.

```cpp
int raw = analogRead(CONTROLLINO_A0);
float voltage = (float)raw * 10.0 / 1023.0;  // 0.0 to 10.0V for 0–10V mode
float milliamps = (float)raw * 20.0 / 1023.0; // 0.0 to 20.0mA for 0–20mA mode
```

---

## RTC (Real-Time Clock)

The Controllino has a built-in RTC (type RV-2123-C2, backed by a supercapacitor — keeps time through power loss):

```cpp
#include <SPI.h>
#include <Controllino.h>

void setup() {
  Controllino_RTC_init(0);  // 0 = 24-hour mode
  // Set time once, then comment out:
  // Controllino_SetTimeDate(day, weekday, month, year, hour, min, sec)
  // weekday: 0=Sunday, 1=Monday, ..., 6=Saturday
  // Controllino_SetTimeDate(2, 3, 4, 26, 14, 30, 0);  // 2026-04-02 Wed 14:30:00
}

void loop() {
  Serial.print(Controllino_GetHour());
  Serial.print(":");
  if (Controllino_GetMinute() < 10) Serial.print("0");
  Serial.println(Controllino_GetMinute());
}
```

Useful for time-based triggers: "start effects at 7pm, stop at midnight".

**MINI note:** Set the "RTC" DIP switch on the board to position "1" to enable the RTC SPI bus connection.

---

## RS485 / Modbus

Controllino (MAXI/MEGA) has a built-in RS485 transceiver. Use the Controllino library API to control it — it manages the DE/RE direction pins for you.

**RS485 direct use:**
```cpp
#include <SPI.h>
#include <Controllino.h>

void setup() {
  Controllino_RS485Init(9600);    // init transceiver + Serial3 at this baud
}

void loop() {
  Controllino_RS485TxEnable();    // switch to transmit
  Serial3.print("Hello RS485");
  Serial3.flush();                // wait for all bytes to send
  Controllino_RS485RxEnable();    // switch back to receive

  if (Serial3.available()) {
    char c = Serial3.read();
  }
}
```

**ModbusMaster library (RTU, as master):**
```cpp
#include <SPI.h>
#include <Controllino.h>
#include <ModbusMaster.h>

ModbusMaster node;

void preTransmission()  { Controllino_RS485TxEnable(); }
void postTransmission() { Controllino_RS485RxEnable(); }

void setup() {
  Controllino_RS485Init(19200);
  Serial3.begin(19200);
  node.begin(1, Serial3);  // slave ID 1, using Serial3
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
}

void loop() {
  uint8_t result = node.readHoldingRegisters(0x00, 2);  // read 2 registers from addr 0
  if (result == node.ku8MBSuccess) {
    uint16_t reg0 = node.getResponseBuffer(0);
    uint16_t reg1 = node.getResponseBuffer(1);
  }
}
```

---

## RS485 Direction Control

Some RS485 implementations need manual DE/RE pin control:

```cpp
#define RS485_DE_PIN CONTROLLINO_D0  // check your wiring

void preTransmission()  { digitalWrite(RS485_DE_PIN, HIGH); }  // enable TX
void postTransmission() { digitalWrite(RS485_DE_PIN, LOW);  }  // enable RX

node.preTransmission(preTransmission);
node.postTransmission(postTransmission);
```

---

## Serial Ports Summary

| Port | Physical | Use |
|---|---|---|
| Serial | USB connector | Debug output to PC |
| Serial1 | TX1/RX1 | Available for peripherals |
| Serial2 | TX2/RX2 | Available for peripherals |
| Serial3 | RS485 transceiver | Modbus RTU, RS485 devices |
