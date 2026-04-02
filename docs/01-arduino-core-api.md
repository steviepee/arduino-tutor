# Arduino Core API Reference

The functions you'll use constantly on any Arduino-compatible board.

---

## Digital I/O

```cpp
// Configure a pin
pinMode(pin, INPUT);         // floating input — usually wrong, use INPUT_PULLUP
pinMode(pin, INPUT_PULLUP);  // internal pull-up resistor — pin reads HIGH when unconnected
pinMode(pin, OUTPUT);        // drive the pin high or low

// Write
digitalWrite(pin, HIGH);  // 5V (or 3.3V on some boards)
digitalWrite(pin, LOW);   // 0V / GND

// Read
int state = digitalRead(pin);  // returns HIGH (1) or LOW (0)
```

**Pitfall:** Floating inputs (INPUT without pull-up) read random garbage. Always use `INPUT_PULLUP` for buttons/switches unless you have an external pull-up resistor.

**Button wiring with INPUT_PULLUP:**
- One side of button → pin
- Other side → GND
- Pin reads HIGH normally, LOW when pressed (inverted logic)

---

## Analog I/O

```cpp
// Read analog voltage — returns 0–1023 for 0V–5V (10-bit ADC)
int raw = analogRead(A0);

// Convert to voltage
float voltage = raw * (5.0 / 1023.0);

// PWM output (simulated analog via pulse-width modulation)
// Only works on PWM-capable pins (marked ~ on board)
analogWrite(pin, 128);  // 0 = fully off, 255 = fully on, 128 = 50% duty cycle
```

**On Controllino:** Analog inputs are 0–10V range (with internal scaling). The library handles conversion.

---

## Timing

```cpp
unsigned long now = millis();   // ms since boot — overflows after ~49 days
unsigned long us  = micros();   // µs since boot — overflows after ~70 minutes
delay(1000);                    // block for 1000ms — AVOID in real code
delayMicroseconds(100);         // block for 100µs
```

### The Right Way: Non-Blocking Timing

```cpp
unsigned long lastRun = 0;
const unsigned long INTERVAL = 1000;  // 1 second

void loop() {
  unsigned long now = millis();
  if (now - lastRun >= INTERVAL) {
    lastRun = now;
    // do the thing
  }
  // other code keeps running every loop iteration
}
```

**Why subtraction works for overflow:** `millis()` is `uint32_t`. When it wraps from 4294967295 to 0, `now - lastRun` still gives the correct elapsed time due to unsigned integer wraparound math.

---

## Serial Communication

```cpp
// In setup():
Serial.begin(9600);   // start at 9600 baud — must match your serial monitor setting
// Common baud rates: 9600, 19200, 38400, 57600, 115200

// Send data
Serial.print("value: ");    // no newline
Serial.println(42);          // with newline
Serial.print(3.14, 4);       // float with 4 decimal places
Serial.write(0xFF);          // send a raw byte

// Receive data
if (Serial.available() > 0) {     // bytes waiting in buffer
  int incoming = Serial.read();   // read one byte (returns -1 if empty)
  String line = Serial.readStringUntil('\n');  // read until newline
}
```

**On Controllino MAXI/MEGA:** Multiple serial ports available:
- `Serial` — USB (for debugging)
- `Serial1`, `Serial2`, `Serial3` — hardware UART pins (for RS485, RPi, other boards)

**F() macro — save SRAM by keeping strings in flash:**
```cpp
// Without F(): string literal is copied to SRAM at boot
Serial.println("System ready");       // costs 13 bytes of SRAM

// With F(): string stays in flash, costs 0 SRAM
Serial.println(F("System ready"));    // do this instead
```
Use `F()` on every string literal passed to `Serial.print/println`. It's the easiest SRAM optimization.

---

## Interrupts

Hardware interrupts let a signal immediately trigger a function, bypassing `loop()`.

```cpp
volatile bool triggered = false;  // MUST be volatile

void onTrigger() {
  // ISR — keep this VERY short
  triggered = true;
}

void setup() {
  pinMode(2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(2), onTrigger, FALLING);
  // FALLING = fires when pin goes HIGH→LOW (button press with INPUT_PULLUP)
  // RISING  = fires on LOW→HIGH
  // CHANGE  = fires on any change
}

void loop() {
  if (triggered) {
    triggered = false;
    // handle the event here, not in the ISR
  }
}
```

**ISR Rules — never break these:**
- No `delay()` or `millis()` inside an ISR
- No `Serial.print()` inside an ISR
- All shared variables MUST be `volatile`
- Keep ISRs to a few lines maximum — set a flag, return

**Multi-byte volatile variables need a critical section:**
```cpp
// 8-bit reads/writes are atomic on AVR — safe without guards
volatile uint8_t byteFlag = 0;  // safe to read directly in loop()

// 16-bit and 32-bit are NOT atomic — two instructions, can be interrupted mid-read
volatile uint32_t pulseCount = 0;

void loop() {
  // WRONG: pulseCount read could be torn between high/low bytes
  Serial.println(pulseCount);

  // CORRECT: disable interrupts while copying the multi-byte value
  noInterrupts();
  uint32_t countCopy = pulseCount;
  interrupts();
  Serial.println(countCopy);
}
```

---

## Wire (I2C)

I2C uses two wires: SDA (data) and SCL (clock). Multiple devices share the bus, each with a unique 7-bit address.

```cpp
#include <Wire.h>

void setup() {
  Wire.begin();  // join as master (no address = master)
  // Wire.begin(8);  // join as slave with address 8
}

// Write to a device
Wire.beginTransmission(0x27);  // target device address
Wire.write(0x00);              // register address
Wire.write(0xFF);              // data byte
Wire.endTransmission();        // send and release bus

// Read from a device
Wire.requestFrom(0x27, 2);     // request 2 bytes from address 0x27
while (Wire.available()) {
  byte b = Wire.read();
}
```

**Gotchas:**
- SDA and SCL need pull-up resistors (typically 4.7kΩ to VCC) — many breakout boards include these
- Each device on the bus must have a unique address — check your sensor's datasheet
- Wire.endTransmission() returns 0 on success; check it when debugging
- Wire buffer on AVR is **32 bytes** — cannot send more than 32 bytes in one transmission
- For reading a register, use repeated start (no stop between write and read): `Wire.endTransmission(false)` then `Wire.requestFrom()`
- Switch to 400kHz fast mode if your devices support it: call `Wire.setClock(400000)` in setup()

---

## SPI

SPI uses 4 wires: MOSI, MISO, SCK, and one SS (slave select) per device.

```cpp
#include <SPI.h>

void setup() {
  SPI.begin();
  pinMode(SS_PIN, OUTPUT);
  digitalWrite(SS_PIN, HIGH);  // deselect device
}

void transfer() {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(SS_PIN, LOW);   // select device
  byte result = SPI.transfer(0xAB);  // send byte, receive byte simultaneously
  digitalWrite(SS_PIN, HIGH);  // deselect
  SPI.endTransaction();
}
```

---

## EEPROM

Non-volatile storage that survives power loss. Limited to ~100,000 write cycles per cell.

```cpp
#include <EEPROM.h>

EEPROM.write(address, value);   // write 1 byte (0–255)
byte val = EEPROM.read(address);

// For larger types:
EEPROM.put(address, myFloat);   // writes sizeof(myFloat) bytes
EEPROM.get(address, myFloat);   // reads back
```

Use for: saving config, last-known state, calibration values. Do NOT write every loop iteration.
