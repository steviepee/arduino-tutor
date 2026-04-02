# Arduino / C++ Tutor Knowledge Base

**Scope:** Arduino, C++ for embedded systems, Controllino PLCs, Raspberry Pi integration, industrial/embedded hardware.  
**Last updated:** 2026-04-02

---

## Table of Contents

1. [Arduino C++ Language Specifics](#1-arduino-c-language-specifics)
2. [Core Arduino APIs](#2-core-arduino-apis)
3. [Controllino Specifics](#3-controllino-specifics)
4. [Raspberry Pi Integration](#4-raspberry-pi-integration)
5. [Common Pitfalls & Gotchas](#5-common-pitfalls--gotchas)
6. [Best Practices for Embedded C++](#6-best-practices-for-embedded-c)
7. [Libraries Worth Knowing](#7-libraries-worth-knowing)
8. [Toolchain & Workflow](#8-toolchain--workflow)

---

## 1. Arduino C++ Language Specifics

### How Arduino C++ Differs from Standard C++

Arduino sketches compile with avr-g++ (AVR) or arm-none-eabi-g++ (ARM). It is valid C++11/14/17 with the following significant omissions and constraints:

| Feature | Status |
|---|---|
| STL (std::vector, std::map, etc.) | Not available on AVR; partial on ARM/SAMD |
| Exceptions (`try`/`catch`/`throw`) | Disabled at compiler level (`-fno-exceptions`) |
| RTTI (`dynamic_cast`, `typeid`) | Disabled (`-fno-rtti`) |
| `new`/`delete` | Available but dangerous on small MCUs |
| `std::string` | Not available; use `String` (risky) or `char[]` |
| Virtual functions | Work but add vtable overhead — use sparingly |
| Templates | Work, but increase code size per instantiation |
| `constexpr` | Fully supported and encouraged |

**Dynamic allocation on AVR:** The heap is tiny (2 KB total SRAM on Uno). Fragmentation accumulates and cannot be compacted. Prefer stack allocation and static allocation for embedded systems.

### Sketch Structure: setup() and loop()

```cpp
void setup() {
    // Runs once after power-on or reset.
    // Initialize hardware, Serial, libraries.
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
    // Runs forever in a tight loop.
    // This IS your main() — the Arduino runtime calls this.
    digitalWrite(LED_BUILTIN, HIGH);
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);
    delay(500);
}
```

Internally, `main()` in the Arduino runtime calls `setup()` once then calls `loop()` in an infinite `while(1)`. You never write `main()`.

### Data Types by Architecture

**Critical:** `int` is **not** a fixed-size type. Its width depends on the MCU.

| Type | AVR (Uno/Mega) | ARM (Due/Zero/SAMD) | x86 (Linux) |
|---|---|---|---|
| `bool` | 1 byte | 1 byte | 1 byte |
| `char` | 1 byte, signed | 1 byte | 1 byte |
| `int` | **2 bytes** | **4 bytes** | 4 bytes |
| `unsigned int` | 2 bytes | 4 bytes | 4 bytes |
| `long` | 4 bytes | 4 bytes | 4 or 8 bytes |
| `long long` | 8 bytes | 8 bytes | 8 bytes |
| `float` | 4 bytes | 4 bytes | 4 bytes |
| `double` | **4 bytes** on AVR | 8 bytes | 8 bytes |
| `word` | 2 bytes | **4 bytes** | varies |

**Best practice: always use fixed-width types** from `<stdint.h>`:

```cpp
uint8_t  counter = 0;      // 8-bit unsigned, 0-255
int8_t   temp_offset = -5; // 8-bit signed, -128 to 127
uint16_t adc_value = 0;    // 16-bit unsigned, 0-65535
int16_t  rpm = -300;       // 16-bit signed
uint32_t timestamp = 0;    // 32-bit unsigned (for millis())
```

**ARM performance note:** On 32-bit ARM, operations on `uint8_t` in registers require masking instructions. Using `uint32_t` for loop counters can be faster even if the value fits in 8 bits.

### Memory Regions: Flash, SRAM, EEPROM

```
ATmega328P (Uno):    Flash=32KB   SRAM=2KB    EEPROM=1KB
ATmega2560 (Mega):   Flash=256KB  SRAM=8KB    EEPROM=4KB
ATSAMD21 (MKR/Zero): Flash=256KB  SRAM=32KB   EEPROM=none (emulated)
```

**Flash (Program Memory):**
- Where your compiled sketch lives.
- Non-volatile, read-only at runtime (on AVR).
- To store constant data here instead of SRAM, use `PROGMEM`.

**SRAM:**
- Where all variables live: global/static (persistent), heap (malloc/new), stack (local vars/function calls).
- Stack grows downward from top of SRAM; heap grows up.
- Stack overflow is silent — it corrupts heap and causes random crashes.

**EEPROM:**
- ~100,000 write cycles before wear-out.
- Persists through power cycles.
- Use `EEPROM.update()` not `EEPROM.write()` to minimize writes.

### PROGMEM — Storing Constants in Flash

On AVR, `const` global variables are copied to SRAM at startup. `PROGMEM` prevents this:

```cpp
#include <avr/pgmspace.h>

// Store a string in Flash, not SRAM
const char greeting[] PROGMEM = "Hello from Flash!";

// Store an array in Flash
const uint8_t lookup_table[] PROGMEM = {10, 20, 30, 40, 50};

void loop() {
    // Must use pgm_read_* functions to read back
    char c = pgm_read_byte(&greeting[0]);
    uint8_t val = pgm_read_byte(&lookup_table[2]);  // reads 30
    
    // For Serial, use F() macro — most convenient
    Serial.println(F("This string stays in Flash"));
}
```

**F() macro** is the easiest approach for string literals:
```cpp
Serial.println(F("Status OK"));   // string in flash, saves SRAM
Serial.print(F("Temp: "));
Serial.println(temperature);
```

On ARM (Due, MKR, Zero), `const` variables are automatically kept in flash. `PROGMEM` is a no-op on those platforms but doesn't break anything.

### Volatile Keyword and ISRs

`volatile` tells the compiler: "this variable may change outside the normal execution flow — do not cache it in a register, always read/write from RAM."

Required for any variable shared between an ISR and `loop()`:

```cpp
volatile bool buttonPressed = false;
volatile uint16_t pulseCount = 0;

void buttonISR() {
    buttonPressed = true;   // atomic on AVR (single byte)
    pulseCount++;            // NOT atomic on AVR for 16-bit! (two 8-bit ops)
}

void loop() {
    if (buttonPressed) {
        buttonPressed = false;
        // handle button
    }
    
    // For multi-byte volatile reads, disable interrupts briefly
    noInterrupts();
    uint16_t count = pulseCount;
    interrupts();
    Serial.println(count);
}
```

**Atomicity on AVR:** 8-bit reads/writes are atomic. 16-bit and wider are NOT — they are multiple instructions and can be interrupted mid-operation. Always use `noInterrupts()`/`interrupts()` around multi-byte volatile reads in `loop()`.

### Inline Functions vs Macros

**Macros** (`#define`):
- Text substitution before compilation.
- No type checking.
- Arguments evaluated multiple times (bug source: `#define SQ(x) ((x)*(x))` — `SQ(i++)` increments twice).
- Arduino's built-in `min()`, `max()`, `abs()` are macros — this is a historical wart.

**Inline functions:**
- Type-safe.
- Arguments evaluated once.
- Compiler may or may not inline (hint only with `inline`).
- Force inline with `__attribute__((always_inline))`.

```cpp
// BAD macro:
#define SCALE(x) ((x) * 3.14)  // no type safety, messy in debugger

// GOOD inline:
inline float scale(float x) { return x * 3.14f; }

// For pin constants, prefer const or constexpr over #define:
constexpr uint8_t LED_PIN = 13;         // type-safe, scoped
constexpr uint8_t SENSOR_PIN = A0;      // works fine
// #define LED_PIN 13                   // also works but no type info
```

### C++ Classes on Arduino

What works:
- Classes, structs, constructors, destructors
- Operator overloading
- Templates (increase code size)
- Virtual functions (add vtable overhead, ~2 bytes per object + vtable in flash)
- Inheritance
- `constexpr` and `static const` class members

What doesn't work / is risky:
- Exceptions (disabled)
- RTTI / `dynamic_cast` (disabled)
- STL containers on AVR
- Global objects with non-trivial constructors (they run before `setup()` — hardware may not be initialized)

```cpp
// Safe class pattern for Arduino
class Blinker {
public:
    Blinker(uint8_t pin, uint16_t interval_ms)
        : _pin(pin), _interval(interval_ms), _lastMillis(0), _state(false) {}

    void begin() { pinMode(_pin, OUTPUT); }

    void update() {
        uint32_t now = millis();
        if (now - _lastMillis >= _interval) {
            _lastMillis = now;
            _state = !_state;
            digitalWrite(_pin, _state);
        }
    }

private:
    uint8_t  _pin;
    uint16_t _interval;
    uint32_t _lastMillis;
    bool     _state;
};

Blinker led(LED_BUILTIN, 500);

void setup() { led.begin(); }
void loop()  { led.update(); }
```

---

## 2. Core Arduino APIs

### Digital I/O

```cpp
pinMode(pin, mode);         // INPUT, OUTPUT, INPUT_PULLUP
digitalWrite(pin, value);   // HIGH or LOW
int val = digitalRead(pin); // returns HIGH or LOW
```

**Always use `INPUT_PULLUP`** for buttons/switches unless you have an external pull-up. A floating pin reads random noise:

```cpp
pinMode(7, INPUT_PULLUP);   // pin is HIGH when button open, LOW when pressed
// Button connects pin to GND, not +5V
```

`digitalPinToInterrupt(pin)` converts Arduino pin number to the interrupt number needed by `attachInterrupt()`. Always use it — the raw interrupt numbers differ between boards.

### Analog I/O

```cpp
int value = analogRead(A0);     // 0-1023 on AVR (10-bit ADC), 0-4095 on 12-bit boards
analogWrite(pin, value);         // PWM: 0-255 duty cycle; not all pins support PWM
analogReference(type);           // DEFAULT (5V or 3.3V), INTERNAL (1.1V AVR), EXTERNAL
```

**PWM pins on Uno:** 3, 5, 6, 9, 10, 11. Frequency ~490 Hz on most pins, ~980 Hz on pins 5 and 6.

**PWM is NOT true analog output** — it's a square wave. Use a low-pass RC filter if you need a real analog voltage.

**ADC conversion:**
```cpp
// Convert ADC reading to voltage (5V board, 10-bit)
float voltage = analogRead(A0) * (5.0 / 1023.0);

// Convert to 0-10V input (Controllino uses resistive divider)
// actual_voltage = adc_voltage * divider_ratio
```

### Timing

```cpp
unsigned long t = millis();         // ms since boot, overflows at ~49.7 days
unsigned long t = micros();         // us since boot, overflows at ~70 minutes
delay(ms);                          // BLOCKS execution — avoid in production
delayMicroseconds(us);              // BLOCKS — same issue, use only for very short waits
```

**Why `delay()` is harmful in real systems:**
- Blocks the CPU entirely — no other code runs.
- Misses button presses, sensor readings, incoming serial data.
- Cannot multitask.
- Fine for blinking an LED in a tutorial; not acceptable in any real application.

**millis() overflow:** `millis()` is `uint32_t`. It wraps from 4,294,967,295 back to 0 after ~49.7 days.

```cpp
// CORRECT: subtraction handles overflow automatically
// When millis() overflows, the subtraction wraps correctly for unsigned types
if (millis() - lastTime >= INTERVAL) { ... }

// WRONG: comparison fails after overflow
if (millis() >= lastTime + INTERVAL) { ... }
```

### Serial Communication

```cpp
Serial.begin(115200);           // call in setup(); common baud rates: 9600, 57600, 115200
Serial.print("value: ");        // no newline
Serial.println(42);             // with newline; works for int, float, String, char*
Serial.print(3.14, 4);         // float with 4 decimal places
Serial.write(0xFF);             // send raw byte

// Reading
if (Serial.available() > 0) {
    char c = Serial.read();         // read one byte
    String s = Serial.readStringUntil('\n');  // read until newline (blocking with timeout)
    int n = Serial.parseInt();      // parse next integer (blocking)
}

Serial.flush();                 // wait for outgoing transmission to complete
```

**Multiple hardware serials on Mega/Controllino:** `Serial` (USB), `Serial1`, `Serial2`, `Serial3` (hardware UARTs on ATmega2560 pins).

**SoftwareSerial** allows additional serial ports on any digital pins but is slower and less reliable — use hardware UART where possible.

### Interrupts

```cpp
// Attach interrupt — do this in setup()
attachInterrupt(digitalPinToInterrupt(2), myISR, FALLING);
// Modes: RISING, FALLING, CHANGE, LOW, HIGH

// ISR rules:
volatile bool flag = false;

void myISR() {
    // KEEP IT SHORT
    flag = true;
    // NO: delay(), millis(), Serial.print(), Wire calls
    // NO: long loops
    // NO: dynamic allocation
}

void loop() {
    if (flag) {
        flag = false;
        // do work here, outside ISR
    }
}

// Disable/enable interrupts around critical sections
noInterrupts();
// read multi-byte volatile variable safely
uint32_t safe_copy = shared_32bit_var;
interrupts();
```

**Interrupt pins by board:**
- Uno: pins 2, 3
- Mega/Controllino MAXI/MEGA: pins 2, 3, 18, 19, 20, 21

### Wire (I2C)

I2C uses two wires: SDA (data) and SCL (clock). Requires pull-up resistors — typically 4.7 kΩ to Vcc.

```cpp
#include <Wire.h>

void setup() {
    Wire.begin();           // join as master (no address)
    // Wire.begin(8);       // join as slave with address 8
    Wire.setClock(400000);  // Fast mode 400kHz (default is 100kHz)
}

// Write to slave device
void writeRegister(uint8_t dev_addr, uint8_t reg, uint8_t value) {
    Wire.beginTransmission(dev_addr);  // 7-bit address
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();            // sends stop condition
}

// Read from slave device
uint8_t readRegister(uint8_t dev_addr, uint8_t reg) {
    Wire.beginTransmission(dev_addr);
    Wire.write(reg);
    Wire.endTransmission(false);       // false = repeated start, no stop
    Wire.requestFrom(dev_addr, (uint8_t)1);
    return Wire.read();
}

// Read multiple bytes
void readBytes(uint8_t dev_addr, uint8_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(dev_addr);
    Wire.write(reg);
    Wire.endTransmission(false);
    Wire.requestFrom(dev_addr, len);
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = Wire.read();
    }
}
```

**I2C Gotchas:**
- Wire library uses 7-bit addresses. Datasheets sometimes show 8-bit (shift right by 1).
- Two devices must not share the same address (common with multiple sensors of same type — check address pins).
- SDA and SCL must have pull-ups to Vcc. Without them, bus won't work.
- Wire buffer on AVR is only 32 bytes. Don't try to send more in one transmission.

### SPI

SPI uses 4 wires: MOSI, MISO, SCK, SS (chip select). Multiple devices can share MOSI/MISO/SCK; each gets its own SS pin.

```cpp
#include <SPI.h>

const uint8_t CS_PIN = 10;

void setup() {
    SPI.begin();
    pinMode(CS_PIN, OUTPUT);
    digitalWrite(CS_PIN, HIGH);  // deselect
}

void spiTransfer() {
    SPISettings settings(4000000, MSBFIRST, SPI_MODE0);
    // SPI modes 0-3 differ in clock polarity and phase — check datasheet
    
    SPI.beginTransaction(settings);
    digitalWrite(CS_PIN, LOW);        // select device
    
    uint8_t response = SPI.transfer(0x42);   // send and receive simultaneously
    SPI.transfer16(0xABCD);                  // 16-bit transfer
    
    digitalWrite(CS_PIN, HIGH);       // deselect
    SPI.endTransaction();
}
```

### EEPROM

```cpp
#include <EEPROM.h>

// Single byte operations
EEPROM.write(address, value);     // writes regardless of current value
EEPROM.update(address, value);    // only writes if value changed — PREFER THIS
uint8_t val = EEPROM.read(address);

// Typed operations (any type, stored as raw bytes)
float f = 3.14;
EEPROM.put(0, f);                 // writes 4 bytes starting at address 0
EEPROM.get(0, f);                 // reads back — use same type

// EEPROM size
int eepromSize = EEPROM.length();  // 1024 on Uno, 4096 on Mega

// Array-style access
EEPROM[5] = 100;
uint8_t x = EEPROM[5];
```

**Warning:** EEPROM wears out at ~100,000 write cycles per byte. Never put `EEPROM.write()` in `loop()` without a guard.

---

## 3. Controllino Specifics

### What is Controllino

Controllino is an industrial-grade PLC (Programmable Logic Controller) that is 100% Arduino-compatible. It uses standard Arduino MCUs (ATmega328P or ATmega2560) packaged with:
- DIN-rail mountable industrial housing
- 24V DC input power
- Industrial I/O (24V digital I/O, 0-10V/4-20mA analog)
- Relays (230V capable)
- Ethernet port (MAXI/MEGA)
- Built-in RTC
- RS485 (MAXI/MEGA)
- All programming done in standard Arduino IDE / arduino-cli

### Model Comparison

| Feature | MINI | MAXI | MAXI Automation | MEGA |
|---|---|---|---|---|
| MCU | ATmega328P | ATmega2560 | ATmega2560 | ATmega2560 |
| Clock | 16 MHz | 16 MHz | 16 MHz | 16 MHz |
| Digital outputs | 8 (2A, 12/24V) | 12 (2A, 12/24V) | 8 (2A, 24V) | 12 high-side + 12 half-bridge |
| Relay outputs | 6 (230V/6A) | 10 | 10 | 16 |
| Analog/Digital inputs | 8 | 12 | 12 analog + 6 digital | 21 |
| Special analog | — | — | 2x 0-10V in/out, 0-20mA | 2x 0-10V/0-20mA out |
| Ethernet | No | Yes | Yes | Yes |
| RS485 | No | Yes | No | Yes |
| RTC | Yes | Yes | Yes | Yes |
| Max supply current | 8A | 20A | — | 30A |

**MICRO** (newer model): Based on RP2040 (dual-core ARM Cortex-M0+), different board package URL.

### Installing Controllino Board Support

**Arduino IDE:**
1. File → Preferences → Additional Boards Manager URLs, add:
   ```
   https://raw.githubusercontent.com/CONTROLLINO-PLC/CONTROLLINO_Library/master/Boards/package_ControllinoHardware_index.json
   ```
2. Tools → Board → Boards Manager → search "CONTROLLINO" → Install
3. Sketch → Include Library → Manage Libraries → search "CONTROLLINO" → Install

**arduino-cli:**
```bash
arduino-cli config add board_manager.additional_urls \
  https://raw.githubusercontent.com/CONTROLLINO-PLC/CONTROLLINO_Library/master/Boards/package_ControllinoHardware_index.json

arduino-cli core update-index
arduino-cli core install controllino:avr

arduino-cli lib install "CONTROLLINO"
```

**FQBNs:**
```
controllino:avr:controllino_mini
controllino:avr:controllino_maxi
controllino:avr:controllino_maxi_automation
controllino:avr:controllino_mega
```

### Controllino Pin Names

Include `<Controllino.h>` and use the named constants instead of raw Arduino pin numbers:

```cpp
#include <Controllino.h>

// Digital outputs
CONTROLLINO_D0  through  CONTROLLINO_D11   // (MEGA has more)

// Analog/Digital inputs
CONTROLLINO_A0  through  CONTROLLINO_A9

// Relay outputs
CONTROLLINO_R0  through  CONTROLLINO_R9   // (MEGA: R0-R15)

// On MINI: also CONTROLLINO_IN0, CONTROLLINO_IN1 (pure digital inputs)

void setup() {
    pinMode(CONTROLLINO_D0, OUTPUT);
    pinMode(CONTROLLINO_A0, INPUT);
    digitalWrite(CONTROLLINO_D0, HIGH);
    int val = analogRead(CONTROLLINO_A0);
}
```

**Relay control** uses the same `digitalWrite()`:
```cpp
digitalWrite(CONTROLLINO_R0, HIGH);  // energize relay 0
digitalWrite(CONTROLLINO_R0, LOW);   // de-energize relay 0
```

### Analog Inputs: 0-10V and 4-20mA

Controllino analog inputs are rated for 24V digital or 0-10V analog. The ADC sees a divided-down voltage (2:1 divider internally). `analogRead()` returns 0-1023 for 0-10V.

```cpp
// Convert analogRead to voltage (0-10V input range, 10-bit ADC)
float voltage = analogRead(CONTROLLINO_A0) * (10.0 / 1023.0);

// For 4-20mA with external 500 Ohm shunt resistor (gives 2-10V across resistor)
// At 4mA: V = 0.004 * 500 = 2.0V → ADC ~ 204
// At 20mA: V = 0.020 * 500 = 10.0V → ADC ~ 1023
float current_mA = (analogRead(CONTROLLINO_A0) / 1023.0 * 10.0 - 2.0) / 0.5;
// (above gives mA; clamp to 4-20 range)
```

### RS485 on Controllino (MAXI / MEGA only)

RS485 uses `Serial3` (UART3 on ATmega2560). The SN65HVD08 transceiver is controlled by DE and RE pins.

```cpp
#include <Controllino.h>

void setup() {
    // Initialize RS485 transceiver (manages DE/RE pins automatically)
    Controllino_RS485Init(9600);   // or 19200, 115200, etc.
    
    // RS485 direction control
    Controllino_RS485RxEnable();   // switch to receive mode
    Controllino_RS485TxEnable();   // switch to transmit mode
    
    // Underlying serial is Serial3
    Serial3.begin(9600);
}

void loop() {
    Controllino_RS485TxEnable();
    Serial3.print("Hello RS485");
    Serial3.flush();               // wait for transmission to complete
    Controllino_RS485RxEnable();
    
    if (Serial3.available()) {
        char c = Serial3.read();
    }
}
```

**Max subscribers:** 32 on one RS485 bus. Max cable length: ~1200 m at low baud rates.  
**Voltage warning:** 5V TTL levels; >5.5V permanently damages the transceiver.

### Modbus RTU with Controllino

**As Modbus RTU Master (reading a sensor/slave):**

```cpp
#include <SPI.h>
#include <Controllino.h>
#include <ModbusMaster.h>

ModbusMaster node;

void preTransmission()  { Controllino_RS485TxEnable(); }
void postTransmission() { Controllino_RS485RxEnable(); }

void setup() {
    Serial.begin(115200);
    Controllino_RS485Init(19200);
    Serial3.begin(19200);
    
    node.begin(1, Serial3);    // slave ID 1, using Serial3
    node.preTransmission(preTransmission);
    node.postTransmission(postTransmission);
}

void loop() {
    uint8_t result;
    uint16_t data[6];

    // Read 6 holding registers starting at address 0
    result = node.readHoldingRegisters(0, 6);
    
    if (result == node.ku8MBSuccess) {
        for (int j = 0; j < 6; j++) {
            data[j] = node.getResponseBuffer(j);
            Serial.print("Reg "); Serial.print(j);
            Serial.print(": "); Serial.println(data[j]);
        }
    } else {
        Serial.print("Modbus error: 0x");
        Serial.println(result, HEX);
    }
    
    delay(1000);
}
```

**Using official ArduinoModbus library (alternative, pairs with ArduinoRS485):**
```cpp
#include <ArduinoRS485.h>
#include <ArduinoModbus.h>

void setup() {
    // ModbusRTUClient is the default instance
    if (!ModbusRTUClient.begin(9600)) {
        Serial.println("Failed to start Modbus RTU Client");
        while (1);
    }
}

void loop() {
    // Read 1 holding register at address 0 from slave ID 1
    int16_t val = ModbusRTUClient.holdingRegisterRead(1, 0);
    if (val == -1) {
        Serial.print("Error: "); Serial.println(ModbusRTUClient.lastError());
    } else {
        Serial.println(val);
    }
    delay(1000);
}
```

### RTC on Controllino

Every Controllino has a built-in RTC (type RV-2123-C2-TA-QC-020) backed by a supercapacitor.

```cpp
#include <SPI.h>
#include <Controllino.h>

void setup() {
    Serial.begin(9600);
    Controllino_RTC_init(0);   // 0 = 24-hour mode
    
    // Set time once (comment out after first upload):
    // Controllino_SetTimeDate(day, weekday, month, year, hour, min, sec)
    // weekday: 0=Sunday, 1=Monday, ..., 6=Saturday
    Controllino_SetTimeDate(2, 3, 4, 26, 14, 30, 0);  // 2026-04-02 Wed 14:30:00
}

void loop() {
    Serial.print(Controllino_GetYear());   Serial.print("-");
    Serial.print(Controllino_GetMonth());  Serial.print("-");
    Serial.print(Controllino_GetDay());    Serial.print(" ");
    Serial.print(Controllino_GetHour());   Serial.print(":");
    Serial.print(Controllino_GetMinute()); Serial.print(":");
    Serial.println(Controllino_GetSecond());
    delay(1000);
}
```

**MINI note:** Set the "RTC" DIP switch on the board to position "1" to enable RTC SPI bus connection.

---

## 4. Raspberry Pi Integration

### Architecture: RPi as Brain, Arduino as Muscles

Recommended division of responsibility:
- **Raspberry Pi:** Network, MQTT broker, Node-RED flows, database, complex logic, web interface.
- **Arduino/Controllino:** Real-time I/O, relay control, sensor reading, PWM outputs, timing-critical tasks.

### USB Serial (Simplest Method)

Connect Arduino to RPi via USB cable. Arduino enumerates as `/dev/ttyACM0` or `/dev/ttyUSB0`.

**Arduino side:**
```cpp
void setup() {
    Serial.begin(115200);
}

void loop() {
    // Send data as CSV
    Serial.print(analogRead(A0));
    Serial.print(",");
    Serial.println(digitalRead(7));
    delay(100);
    
    // Receive commands
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        if (cmd == "ON")  digitalWrite(LED_BUILTIN, HIGH);
        if (cmd == "OFF") digitalWrite(LED_BUILTIN, LOW);
    }
}
```

**Raspberry Pi side (Python/pyserial):**
```python
import serial
import time

ser = serial.Serial('/dev/ttyACM0', 115200, timeout=1)
time.sleep(2)          # wait for Arduino reset after serial open
ser.reset_input_buffer()

while True:
    # Read from Arduino
    if ser.in_waiting > 0:
        line = ser.readline().decode('utf-8').rstrip()
        parts = line.split(',')
        adc_val = int(parts[0])
        digital_val = int(parts[1])
        print(f"ADC={adc_val}, Digital={digital_val}")
    
    # Send command to Arduino
    ser.write(b"ON\n")
    time.sleep(0.5)
    ser.write(b"OFF\n")
    time.sleep(0.5)
```

**Setup on RPi:**
```bash
sudo adduser $USER dialout    # grant serial port access; reboot required
pip3 install pyserial
ls /dev/tty*                  # find the port
```

### GPIO Serial (UART, no USB)

RPi GPIO pins 8 (TX) and 10 (RX) are 3.3V logic. Arduino Uno/Mega are 5V.

**CRITICAL:** You MUST use a logic level shifter on the RX line of RPi (Arduino TX → RPi RX is fine; RPi TX (3.3V) → Arduino RX is usually tolerated on 5V AVR, but Arduino TX (5V) → RPi RX WILL DAMAGE the RPi).

**Safe setup:**
```
RPi TX (3.3V) → Arduino RX    (OK, AVR tolerates 3.3V high)
Arduino TX (5V) → Level shifter → RPi RX
```

For 3.3V Arduinos (Due, Zero, MKR series): direct connection OK, no level shifter needed.

**Enable RPi UART:**
```bash
# In /boot/config.txt or raspi-config:
enable_uart=1
# Disable console on serial: remove "console=serial0,115200" from /boot/cmdline.txt
# UART device: /dev/serial0 or /dev/ttyAMA0
```

### I2C Between RPi and Arduino

RPi is 3.3V I2C master; Arduino is 5V I2C slave. Use bidirectional level shifter (BSS138 or PCA9306).

```cpp
// Arduino as I2C slave
#include <Wire.h>

#define SLAVE_ADDR 0x08

void receiveEvent(int bytes) {
    while (Wire.available()) {
        char c = Wire.read();
        // handle received data
    }
}

void requestEvent() {
    uint8_t data[4] = {10, 20, 30, 40};
    Wire.write(data, 4);
}

void setup() {
    Wire.begin(SLAVE_ADDR);
    Wire.onReceive(receiveEvent);
    Wire.onRequest(requestEvent);
}
```

**Python (smbus2) on RPi:**
```python
from smbus2 import SMBus

ARDUINO_ADDR = 0x08

with SMBus(1) as bus:
    # Write to Arduino
    bus.write_byte(ARDUINO_ADDR, 42)
    
    # Read 4 bytes from Arduino
    data = bus.read_i2c_block_data(ARDUINO_ADDR, 0, 4)
    print(data)  # [10, 20, 30, 40]
```

### MQTT: RPi as Broker, Arduino as Client

**RPi Mosquitto broker setup:**
```bash
sudo apt install mosquitto mosquitto-clients
sudo systemctl enable mosquitto
# Test: mosquitto_pub -t test/topic -m "hello"
```

**Arduino MQTT client (PubSubClient library, Controllino/Mega with Ethernet):**
```cpp
#include <SPI.h>
#include <Ethernet.h>
#include <PubSubClient.h>

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
IPAddress broker(192, 168, 1, 100);   // RPi IP

EthernetClient ethClient;
PubSubClient mqttClient(ethClient);

void callback(char* topic, byte* payload, unsigned int length) {
    String msg;
    for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
    
    if (String(topic) == "plant/relay") {
        digitalWrite(CONTROLLINO_R0, msg == "ON" ? HIGH : LOW);
    }
}

void reconnect() {
    while (!mqttClient.connected()) {
        if (mqttClient.connect("controllino-1")) {
            mqttClient.subscribe("plant/relay");
        } else {
            delay(5000);
        }
    }
}

void setup() {
    Ethernet.begin(mac);
    mqttClient.setServer(broker, 1883);
    mqttClient.setCallback(callback);
}

void loop() {
    if (!mqttClient.connected()) reconnect();
    mqttClient.loop();
    
    // Publish sensor data every 5 seconds
    static uint32_t lastPublish = 0;
    if (millis() - lastPublish >= 5000) {
        lastPublish = millis();
        char buf[16];
        int val = analogRead(CONTROLLINO_A0);
        snprintf(buf, sizeof(buf), "%d", val);
        mqttClient.publish("plant/sensor/a0", buf);
    }
}
```

**PubSubClient constraints:**
- Default max message size: 256 bytes (configurable via `MQTT_MAX_PACKET_SIZE` in PubSubClient.h).
- QoS 0 publish only; subscribe at QoS 0 or 1.
- Keepalive default: 15 seconds.

### Node-RED on RPi as Industrial Gateway

Node-RED is a flow-based programming tool, ideal for bridging protocols:

```bash
# Install on RPi
bash <(curl -sL https://raw.githubusercontent.com/node-red/linux-installers/master/deb/update-nodejs-and-nodered)
sudo systemctl enable nodered
# Access: http://raspberrypi:1880
```

**Typical IIoT flow:** Controllino → Modbus RTU/RS485 → RPi serial → Node-RED → MQTT → cloud/dashboard

**Useful Node-RED modules:**
- `node-red-contrib-modbus` — Modbus RTU/TCP read/write
- `node-red-dashboard` — web UI widgets
- `node-red-contrib-mqtt-broker` — embedded broker

---

## 5. Common Pitfalls & Gotchas

### Integer Overflow on 8/16-bit Systems

```cpp
// WRONG: int is 16-bit on AVR; max 32767
int sensorVal = analogRead(A0);   // 0-1023, fine
int product = sensorVal * 100;    // 1023 * 100 = 102300 — OVERFLOWS int on AVR!

// CORRECT:
long product = (long)sensorVal * 100;   // cast first, then multiply
uint32_t product2 = (uint32_t)sensorVal * 100;
```

### Blocking Code

```cpp
// BAD: nothing else can happen during these delays
digitalWrite(relay, HIGH);
delay(5000);
digitalWrite(relay, LOW);
delay(5000);

// GOOD: non-blocking (see Section 6 for full pattern)
```

### String Class vs char Arrays

```cpp
// RISKY on AVR — String uses heap, can fragment memory
String msg = "Hello";
msg += sensorValue;             // heap realloc on every concatenation
Serial.println(msg);

// SAFE — char arrays on stack, no heap involved
char msg[32];
snprintf(msg, sizeof(msg), "Hello %d", sensorValue);
Serial.println(msg);

// If you must use String, at least pre-reserve:
String msg2;
msg2.reserve(32);               // single allocation upfront
```

### Floating Point on AVR (Slow)

AVR has no FPU. Float operations are done in software (~200+ cycles each). For sensor scaling where speed matters:

```cpp
// SLOW on AVR:
float celsius = (analogRead(A0) * 5.0 / 1023.0 - 0.5) * 100.0;

// FAST: fixed-point, multiply by 100 to keep 2 decimal places as integer
// celsius_x100 = ((adc * 500) / 1023 - 50)  [units: 0.01°C]
int32_t celsius_x100 = ((int32_t)analogRead(A0) * 500L) / 1023 - 50;
// To print: Serial.print(celsius_x100 / 100); Serial.print("."); Serial.print(celsius_x100 % 100);
```

### Stack Overflow on Small MCUs

Symptoms: random resets, garbage output, corrupted variables. No error message.

Prevention:
- Keep local variable arrays small (don't do `char buf[512]` in a function on an Uno).
- Avoid deep recursion.
- Monitor with `freeMemory()` function (from MemoryFree library).

```cpp
// Check available heap+stack space (AVR only)
extern int __heap_start, *__brkval;
int freeMemory() {
    int v;
    return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}
```

### Floating Pins (Missing INPUT_PULLUP)

```cpp
// WRONG: pin floats, reads random values
pinMode(7, INPUT);
if (digitalRead(7) == LOW) { ... }  // unreliable!

// CORRECT: enable internal pull-up
pinMode(7, INPUT_PULLUP);
// Now: pin HIGH = button open, pin LOW = button pressed (to GND)
```

### millis() Overflow — Correct Pattern

```cpp
uint32_t lastTime = 0;
const uint32_t INTERVAL = 1000;

void loop() {
    uint32_t now = millis();
    // subtraction with unsigned types correctly handles wraparound
    if (now - lastTime >= INTERVAL) {
        lastTime = now;
        // do periodic work
    }
}
```

### 5V vs 3.3V Logic Levels

| Board | Logic Level | Tolerates 5V? |
|---|---|---|
| Arduino Uno, Mega, Nano | 5V | N/A |
| Arduino Due, Zero, MKR | 3.3V | **NO** |
| Raspberry Pi (all) | 3.3V | **NO** |
| ESP32 | 3.3V | **NO** |
| Controllino MINI/MAXI/MEGA | 5V | N/A |

**Level shifter options:**
- BSS138 FET-based bidirectional shifter (good for I2C)
- 74AHCT125 (unidirectional, 3.3V → 5V or logic buffer)
- Resistor voltage divider (unidirectional, 5V → 3.3V, not for high-speed)

### I2C Pull-up Resistors

Without pull-ups, I2C bus won't work at all. Many modules include onboard 4.7 kΩ pull-ups — check before adding more (multiple pull-ups in parallel lower resistance and slow down bus).

Typical values:
- 100 kHz (standard): 4.7 kΩ
- 400 kHz (fast): 2.2 kΩ
- 1 MHz (fast+): 1 kΩ or less

### Serial.begin() and Baud Rate Mismatch

Garbage serial output almost always means mismatched baud rates. Both sides must match exactly.

```cpp
// ALWAYS call Serial.begin() before any Serial.print()
void setup() {
    Serial.begin(115200);   // must match Arduino IDE serial monitor setting
    Serial.println(F("Boot OK"));
}
```

---

## 6. Best Practices for Embedded C++

### Non-Blocking State Machine with millis()

Replace every `delay()` with a timer check. Multiple independent "tasks" can run concurrently in `loop()`:

```cpp
// Multiple non-blocking timers
uint32_t lastBlink = 0;
uint32_t lastSensor = 0;
bool ledState = false;

void loop() {
    uint32_t now = millis();

    // Task 1: blink LED every 500ms
    if (now - lastBlink >= 500UL) {
        lastBlink = now;
        ledState = !ledState;
        digitalWrite(LED_BUILTIN, ledState);
    }

    // Task 2: read sensor every 2000ms
    if (now - lastSensor >= 2000UL) {
        lastSensor = now;
        int val = analogRead(A0);
        Serial.println(val);
    }

    // Task 3: check button every loop iteration (no timer needed)
    if (digitalRead(7) == LOW) {
        // handle immediately
    }
}
```

### Finite State Machine (FSM) Pattern

FSMs are the standard pattern for complex, multi-step behavior without blocking:

```cpp
enum class State : uint8_t {
    IDLE,
    HEATING,
    COOLING,
    FAULT
};

State currentState = State::IDLE;
uint32_t stateEnteredAt = 0;

void setState(State next) {
    currentState = next;
    stateEnteredAt = millis();
}

void loop() {
    uint32_t now = millis();

    switch (currentState) {
        case State::IDLE:
            if (digitalRead(START_BTN) == LOW) {
                digitalWrite(HEATER_PIN, HIGH);
                setState(State::HEATING);
            }
            break;

        case State::HEATING:
            if (now - stateEnteredAt >= 30000UL) {  // heat for 30s
                digitalWrite(HEATER_PIN, LOW);
                digitalWrite(FAN_PIN, HIGH);
                setState(State::COOLING);
            }
            if (readTemp() > MAX_TEMP) {
                digitalWrite(HEATER_PIN, LOW);
                setState(State::FAULT);
            }
            break;

        case State::COOLING:
            if (now - stateEnteredAt >= 60000UL) {  // cool for 60s
                digitalWrite(FAN_PIN, LOW);
                setState(State::IDLE);
            }
            break;

        case State::FAULT:
            // flash error LED, wait for reset
            break;
    }
}
```

### Debouncing Buttons

```cpp
const uint8_t BUTTON_PIN = 7;
const uint16_t DEBOUNCE_MS = 50;

bool lastRawState = HIGH;
bool stableState = HIGH;
uint32_t lastChangeTime = 0;
bool buttonEvent = false;   // true for one loop iteration when press confirmed

void readButton() {
    bool rawState = digitalRead(BUTTON_PIN);
    uint32_t now = millis();

    if (rawState != lastRawState) {
        lastChangeTime = now;
        lastRawState = rawState;
    }

    if (now - lastChangeTime >= DEBOUNCE_MS && rawState != stableState) {
        stableState = rawState;
        if (stableState == LOW) {   // LOW = pressed (INPUT_PULLUP)
            buttonEvent = true;
        }
    }
}

void setup() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
    buttonEvent = false;
    readButton();
    if (buttonEvent) {
        // handle confirmed button press
        Serial.println("Button pressed!");
    }
}
```

### PID Control Basics

```cpp
// Simple PID for process control
struct PID {
    float kp, ki, kd;
    float integral = 0;
    float lastError = 0;
    float outputMin, outputMax;

    float compute(float setpoint, float measured, float dt_sec) {
        float error = setpoint - measured;
        integral += error * dt_sec;
        float derivative = (error - lastError) / dt_sec;
        lastError = error;

        float output = kp * error + ki * integral + kd * derivative;
        // clamp
        if (output > outputMax) { output = outputMax; integral -= error * dt_sec; }
        if (output < outputMin) { output = outputMin; integral -= error * dt_sec; }
        return output;
    }
};

PID tempController = {2.0, 0.5, 0.1, 0, 255};
```

### Watchdog Timer (AVR)

```cpp
#include <avr/wdt.h>

void setup() {
    // Enable watchdog with 2-second timeout
    wdt_enable(WDTO_2S);   // options: WDTO_15MS, WDTO_250MS, WDTO_1S, WDTO_2S, WDTO_8S
    Serial.begin(115200);
}

void loop() {
    wdt_reset();   // "pet the watchdog" — must happen before timeout
    
    // If code hangs here for >2 seconds, MCU auto-resets
    doWork();
}
```

**Caveat:** Some bootloaders (especially old Optiboot) do not properly disable the watchdog before running the bootloader, causing a reboot loop. Use the WDT disable pattern if needed:

```cpp
// In setup(), call early:
MCUSR &= ~(1 << WDRF);   // clear watchdog reset flag
wdt_disable();             // disable before re-enabling with correct timeout
```

### Code Organization: .h / .cpp Files

For projects larger than ~200 lines, split into separate files:

```
project/
├── project.ino          # just setup() and loop()
├── sensors.h            # declarations
├── sensors.cpp          # implementations
├── comms.h
└── comms.cpp
```

```cpp
// sensors.h
#pragma once
#include <stdint.h>

float readTemperature();
uint16_t readADC(uint8_t channel);
```

```cpp
// sensors.cpp
#include "sensors.h"
#include <Arduino.h>

float readTemperature() {
    int raw = analogRead(A0);
    return raw * (5.0f / 1023.0f) * 100.0f - 50.0f;
}
```

### #define vs const vs constexpr for Pin Definitions

```cpp
// #define: no type, no scope, can be redefined
#define LED_PIN 13              // works, but risky in large projects

// const: typed, scoped, can't be used as template param
const uint8_t LED_PIN = 13;    // preferred in C-style Arduino code

// constexpr: typed, scoped, compile-time constant, usable everywhere
constexpr uint8_t LED_PIN = 13;  // best practice in C++11 and later
constexpr uint8_t SENSOR_PIN = A0;
```

---

## 7. Libraries Worth Knowing

### PubSubClient (MQTT)

- GitHub: `knolleary/pubsubclient`
- Works with any Arduino `Client`-compatible transport: Ethernet, WiFi, ESP8266, ESP32.
- Install: `arduino-cli lib install "PubSubClient"`
- Max packet size default: 256 bytes — increase `MQTT_MAX_PACKET_SIZE` in the header if needed.
- QoS: publish QoS 0 only; subscribe QoS 0 or 1.

### ArduinoJson (v7 current)

```cpp
#include <ArduinoJson.h>

// Serialize (build JSON)
JsonDocument doc;
doc["sensor"] = "temperature";
doc["value"] = 23.5;
doc["unit"] = "C";

char output[128];
serializeJson(doc, output);       // to char buffer
serializeJson(doc, Serial);       // direct to stream
String jsonStr;
serializeJson(doc, jsonStr);      // to String

// Deserialize (parse JSON)
const char* input = "{\"cmd\":\"ON\",\"pin\":5}";
JsonDocument doc2;
DeserializationError err = deserializeJson(doc2, input);
if (!err) {
    const char* cmd = doc2["cmd"];
    int pin = doc2["pin"];
}
```

- v7 removed `StaticJsonDocument` / `DynamicJsonDocument` — just use `JsonDocument`.
- On AVR, be conservative with document size; use `measureJson()` to check.
- Install: `arduino-cli lib install "ArduinoJson"`

### ModbusMaster

- GitHub: `4-20ma/ModbusMaster`
- Supports all Modbus function codes: read/write coils, discrete inputs, holding registers, input registers.
- Requires DE/RE callback functions for RS485 half-duplex.
- See Section 3 for full code example.
- Install: `arduino-cli lib install "ModbusMaster"`

### ArduinoModbus + ArduinoRS485 (official Arduino libraries)

- More modern alternative to ModbusMaster.
- Works as RTU master/server or TCP client/server.
- Closely integrates with the RS485 library for direction control.
- Install: `arduino-cli lib install "ArduinoModbus" "ArduinoRS485"`

### OneWire + DallasTemperature (DS18B20)

```cpp
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire oneWire(4);            // data pin with 4.7kΩ pull-up to Vcc
DallasTemperature sensors(&oneWire);

void setup() {
    sensors.begin();
    sensors.setResolution(12);  // 9, 10, 11, or 12 bit
}

void loop() {
    sensors.requestTemperatures();     // blocking conversion (~750ms at 12-bit)
    float tempC = sensors.getTempCByIndex(0);
    if (tempC == DEVICE_DISCONNECTED_C) { /* handle error */ }
    Serial.println(tempC);
    delay(1000);
}
```

Multiple sensors on one wire — each has unique 64-bit address. Use `getAddress()` to enumerate.

Install: `arduino-cli lib install "OneWire" "DallasTemperature"`

### DHT (Temperature + Humidity)

```cpp
#include <DHT.h>
DHT dht(4, DHT22);   // pin, type (DHT11, DHT22, DHT21)

void setup() { dht.begin(); }

void loop() {
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
        Serial.println("DHT read failed");
        return;
    }
    Serial.print("H: "); Serial.print(h);
    Serial.print("%  T: "); Serial.println(t);
    delay(2000);   // DHT22 minimum sample interval: 2s
}
```

Install: `arduino-cli lib install "DHT sensor library"`

### LiquidCrystal_I2C

```cpp
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);   // I2C address, cols, rows

void setup() {
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Hello World");
}
```

Install: `arduino-cli lib install "LiquidCrystal I2C"`

### AccelStepper

Non-blocking stepper motor control with acceleration/deceleration profiles:

```cpp
#include <AccelStepper.h>

// DRIVER mode: step pin + direction pin
AccelStepper stepper(AccelStepper::DRIVER, 3, 2);

void setup() {
    stepper.setMaxSpeed(1000);     // steps/sec
    stepper.setAcceleration(500);  // steps/sec²
    stepper.moveTo(2000);          // target position in steps
}

void loop() {
    stepper.run();  // call every loop — does one step if needed, non-blocking
    
    if (stepper.distanceToGo() == 0) {
        stepper.moveTo(-stepper.currentPosition());  // reverse
    }
}
```

Install: `arduino-cli lib install "AccelStepper"`

### TimerOne / TimerThree

Hardware timer interrupts for precise periodic callbacks — independent of `loop()`:

```cpp
#include <TimerOne.h>

volatile uint32_t timerCount = 0;

void timerISR() {
    timerCount++;
}

void setup() {
    Timer1.initialize(1000);        // period in microseconds (1ms = 1kHz)
    Timer1.attachInterrupt(timerISR);
}
```

**Note:** TimerOne uses Timer1 (conflicts with PWM on pins 9, 10 on Uno). TimerThree uses Timer3 (Mega only).

Install: `arduino-cli lib install "TimerOne"`

### Servo

```cpp
#include <Servo.h>
Servo myServo;

void setup() {
    myServo.attach(9);    // PWM pin
}

void loop() {
    myServo.write(0);     // 0 degrees
    delay(1000);
    myServo.write(90);    // 90 degrees
    delay(1000);
    myServo.write(180);   // 180 degrees
    delay(1000);
}
```

**Note:** Servo library disables PWM on pins 9 and 10 on Uno/Mega.

---

## 8. Toolchain & Workflow

### arduino-cli Essential Commands

```bash
# Install / update
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
arduino-cli version

# Core (board) management
arduino-cli core update-index
arduino-cli core install arduino:avr      # Uno, Nano, Mega
arduino-cli core install arduino:samd     # MKR, Zero
arduino-cli core install arduino:megaavr  # Nano Every
arduino-cli core install controllino:avr  # all Controllino AVR boards

# List installed cores
arduino-cli core list

# Library management
arduino-cli lib update-index
arduino-cli lib install "PubSubClient"
arduino-cli lib install "ArduinoJson"
arduino-cli lib install "CONTROLLINO"
arduino-cli lib install "ModbusMaster"
arduino-cli lib search "Modbus"

# Compile
arduino-cli compile --fqbn arduino:avr:uno ./MySketch
arduino-cli compile --fqbn arduino:avr:mega2560 ./MySketch
arduino-cli compile --fqbn controllino:avr:controllino_maxi ./MySketch

# Upload
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno ./MySketch
arduino-cli upload -p COM3 --fqbn controllino:avr:controllino_mega ./MySketch

# Compile + upload in one step
arduino-cli compile --fqbn arduino:avr:uno ./MySketch --upload -p /dev/ttyACM0

# Serial monitor
arduino-cli monitor -p /dev/ttyACM0 --config baudrate=115200

# List connected boards
arduino-cli board list
```

### Common FQBNs

```
arduino:avr:uno                        Arduino Uno
arduino:avr:mega    (cpu=atmega2560)   Arduino Mega 2560
arduino:avr:nano    (cpu=atmega328)    Arduino Nano (old bootloader)
arduino:avr:nano    (cpu=atmega328new) Arduino Nano (new bootloader)
arduino:samd:mkr1000                   Arduino MKR1000
arduino:samd:mkrwifi1010               Arduino MKR WiFi 1010
arduino:samd:arduino_zero_native       Arduino Zero
arduino:megaavr:nona4809               Arduino Nano Every
controllino:avr:controllino_mini
controllino:avr:controllino_maxi
controllino:avr:controllino_maxi_automation
controllino:avr:controllino_mega
```

### PlatformIO (Alternative to Arduino IDE)

PlatformIO + VS Code is the professional workflow for larger projects.

**platformio.ini:**
```ini
[env:uno]
platform = atmelavr
board = uno
framework = arduino
lib_deps =
    knolleary/PubSubClient @ ^2.8
    bblanchon/ArduinoJson @ ^7.0
    4-20ma/ModbusMaster @ ^2.0.1

[env:controllino_maxi]
platform = atmelavr
board = controllino_maxi
framework = arduino
lib_deps =
    CONTROLLINO/CONTROLLINO
    4-20ma/ModbusMaster
```

**Key advantages over Arduino IDE:**
- Version-pinned library dependencies per project.
- Full IntelliSense and auto-completion in VS Code.
- Multiple build environments in one config.
- Git-friendly (no IDE-specific project structure).
- Unified CLI: `pio run`, `pio run -t upload`, `pio device monitor`.

### Inspecting Compiled Output

```bash
# Find .elf after compilation (arduino-cli puts it in temp dir or --build-path)
arduino-cli compile --fqbn arduino:avr:uno ./MySketch --build-path ./build

# Disassemble to inspect generated code
avr-objdump -d build/MySketch.ino.elf | less

# Check symbol sizes (find what's eating flash/RAM)
avr-nm --size-sort -C build/MySketch.ino.elf | tail -20

# Show memory usage summary
avr-size --mcu=atmega328p -C build/MySketch.ino.elf
```

### Serial Debugging Without a Debugger

Techniques in order of overhead:
1. `Serial.println()` — simple, but blocks and uses SRAM for strings.
2. `Serial.println(F("msg"))` — saves SRAM with F() macro.
3. Binary debug output — send raw bytes, decode on PC (less overhead).
4. Toggle a spare GPIO pin and watch on oscilloscope/logic analyzer (zero-overhead timing debug).
5. Write to EEPROM at crash points (survives reset, useful for crash post-mortem).

```cpp
// Lightweight debug macro — compiles to nothing when DEBUG not defined
#ifdef DEBUG
  #define DBG(x) Serial.println(x)
  #define DBGF(x) Serial.println(F(x))
#else
  #define DBG(x)
  #define DBGF(x)
#endif
```

### Unit Testing for Arduino

**AUnit** (by Brian Park — most actively maintained):
```bash
arduino-cli lib install "AUnit"
```

```cpp
#include <AUnit.h>

// Test file: test_sensors.ino
test(voltage_conversion) {
    int adc = 512;
    float v = adc * (5.0 / 1023.0);
    assertNear(v, 2.5, 0.01);
}

test(overflow_safe_subtraction) {
    uint32_t a = 10;
    uint32_t b = UINT32_MAX - 5;   // simulates recent millis near overflow
    // time since b = a + WRAP = 16
    assertEqual(a - b, (uint32_t)16);  // unsigned subtraction wraps correctly
}

void setup() {}
void loop() { aunit::TestRunner::run(); }
```

Run on hardware (output to Serial) or in simulator. For host-based testing (no hardware), consider **Arduino-CMake-Toolchain** + native target compilation.

---

## Quick Reference: ISR Rules Cheatsheet

| Rule | Reason |
|---|---|
| Keep ISR short (< ~50 µs) | Other interrupts are blocked while ISR runs |
| All shared variables: `volatile` | Prevents compiler from caching in registers |
| Multi-byte reads: `noInterrupts()`/`interrupts()` | AVR: 16+ bit is not atomic |
| No `delay()` or `millis()` | These depend on Timer0 interrupt |
| No `Serial.print()` | Uses interrupt-driven TX buffer |
| No `Wire` or `SPI` calls | Those use interrupts internally |
| Set a flag, do work in `loop()` | Keeps ISR short and safe |
| Use `digitalPinToInterrupt(pin)` | Pin numbers differ between boards |

## Quick Reference: Memory Saving on AVR

| Technique | Savings |
|---|---|
| `F()` macro on string literals | ~10-100+ bytes SRAM per string |
| `PROGMEM` for large const arrays | Bytes = array size |
| Use `uint8_t` instead of `int` | 1 byte instead of 2 |
| `EEPROM.update()` instead of `write()` | Extends EEPROM life |
| Avoid `String` class, use `char[]` | Prevents heap fragmentation |
| `snprintf` instead of `String` concatenation | Stack-based, no heap |
| `Serial.begin()` buffer is 64 bytes | Reduce if memory-tight |
| Static local vars instead of global | No overhead difference, but better scope |
