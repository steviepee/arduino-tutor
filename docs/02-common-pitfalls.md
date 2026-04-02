# Common Pitfalls & How to Avoid Them

These are the mistakes that waste the most time. Read this before writing any real code.

---

## 1. Blocking with `delay()`

**The problem:**
```cpp
void loop() {
  digitalWrite(FOG_PIN, HIGH);
  delay(3000);               // NOTHING else happens for 3 seconds
  digitalWrite(FOG_PIN, LOW);
  delay(500);
}
```
While `delay()` runs, you cannot read sensors, respond to buttons, update outputs, or do anything else. On a haunted house controller with multiple simultaneous effects, this kills you.

**The fix — millis-based timer:**
```cpp
unsigned long fogStart = 0;
bool fogOn = false;

void loop() {
  unsigned long now = millis();

  if (!fogOn && triggerCondition) {
    fogOn = true;
    fogStart = now;
    digitalWrite(FOG_PIN, HIGH);
  }

  if (fogOn && now - fogStart >= 3000) {
    fogOn = false;
    digitalWrite(FOG_PIN, LOW);
  }

  // Everything else keeps running here
}
```

---

## 2. Integer Overflow

**The problem:**
```cpp
int count = 30000;
count += 5000;   // Silent overflow on AVR — int is 16-bit, max 32767
// count is now -27536, not 35000
```

**The fix:** Use appropriate types.
```cpp
uint32_t count = 30000;
count += 5000;   // 35000 — correct
```

Rule of thumb: use `uint32_t` for anything that might exceed 32767. Use `uint8_t` for small counters (saves RAM). Never use bare `int` for millis() return values.

---

## 3. Floating Input Pins

**The problem:**
```cpp
pinMode(7, INPUT);
if (digitalRead(7) == HIGH) { ... }  // reads random noise — garbage
```

An unconnected input pin floats between HIGH and LOW randomly.

**The fix:**
```cpp
pinMode(7, INPUT_PULLUP);  // internal resistor pulls pin HIGH when nothing connected
// Wire button: pin → button → GND
// Pin reads LOW when button pressed, HIGH when released
```

---

## 4. `String` Class on AVR

**The problem:**
```cpp
String msg = "Hello";
msg += " World";   // dynamic heap allocation — fragments the tiny 2KB SRAM on Uno
// After enough of these, heap and stack collide → random crashes
```

**The fix:** Use `char` arrays for anything performance-critical.
```cpp
char msg[32];
strcpy(msg, "Hello");
strcat(msg, " World");
Serial.println(msg);

// Or for formatting:
char buf[32];
snprintf(buf, sizeof(buf), "Temp: %d C", temperature);
Serial.println(buf);
```

On Controllino MEGA (8KB SRAM), `String` is less catastrophic but still avoid it in tight loops or ISR-adjacent code.

---

## 5. ISR Variable Not Marked `volatile`

**The problem:**
```cpp
bool triggered = false;  // missing volatile

void isr() { triggered = true; }

void loop() {
  if (triggered) { ... }  // compiler may optimize this away entirely
}
```

The compiler sees `triggered` never changes in `loop()` and caches it in a register — your ISR's write to RAM is never seen.

**The fix:**
```cpp
volatile bool triggered = false;
```

---

## 6. Calling `delay()` or `Serial` Inside an ISR

```cpp
void isr() {
  delay(100);         // BROKEN — delay() relies on timer interrupts which are now blocked
  Serial.println("x"); // BROKEN — Serial uses interrupts internally
}
```

ISRs disable other interrupts while running. Both `delay()` and `Serial` depend on interrupts. The sketch will hang or produce garbage.

**Fix:** Set a flag in the ISR, handle everything in `loop()`.

---

## 7. Wrong Type for `millis()` Result

```cpp
int start = millis();  // WRONG — int is 16-bit on AVR, millis() returns uint32_t
// wraps and breaks after 32 seconds
```

**Fix:**
```cpp
unsigned long start = millis();  // correct — 32-bit unsigned
```

---

## 8. Forgetting `Serial.begin()`

```cpp
void setup() {
  // forgot Serial.begin(9600);
}
void loop() {
  Serial.println("hello");  // sends garbage / nothing — baud rate never set
}
```

Always call `Serial.begin(baud)` in `setup()` before any Serial use. The baud rate in your serial monitor must match.

---

## 9. Comparing Signed and Unsigned

```cpp
uint8_t x = 200;
int y = -1;
if (x > y) { ... }  // FALSE — -1 becomes 255 when compared as unsigned
```

Avoid mixing signed and unsigned in comparisons. Use explicit casts when necessary.

---

## 10. 5V vs 3.3V Logic Levels

Controllino MAXI/MEGA: 5V logic
Raspberry Pi GPIO: 3.3V logic

Connecting a 5V Arduino output directly to an RPi GPIO input **will damage the Pi**. Use a level shifter or voltage divider on the signal line.

**Safe voltage divider for a single direction (Arduino TX → RPi RX):**
```
Arduino TX (5V) → 1kΩ → RPi RX
                         ↕
                        2kΩ
                         ↕
                        GND
```
Output = 5V × (2kΩ / (1kΩ + 2kΩ)) = 3.33V ✓

For bidirectional: use a dedicated level shifter IC (e.g., TXB0108, BSS138-based board).

---

## 11. Not Checking I2C Addresses

Every I2C device needs a unique 7-bit address on the bus. Two devices with the same address = corrupted reads with no error message.

Run an I2C scanner to find all devices:
```cpp
#include <Wire.h>
void setup() {
  Wire.begin();
  Serial.begin(9600);
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found device at 0x");
      Serial.println(addr, HEX);
    }
  }
}
void loop() {}
```

---

## 12. Float Math Being Slow on AVR

The ATmega2560 has no floating point unit. Every `float` operation is a software routine — roughly 200+ CPU cycles. For sensor scaling in fast loops, use fixed-point integer math instead:

```cpp
// SLOW: 3 float ops per reading
float celsius = analogRead(A0) * (5.0 / 1023.0) * 100.0 - 50.0;

// FAST: integer only, result is °C × 100
// e.g. 2315 means 23.15°C
int32_t celsius_x100 = ((int32_t)analogRead(A0) * 500L) / 1023 - 50;

// Print it:
Serial.print(celsius_x100 / 100);
Serial.print(".");
Serial.println(celsius_x100 % 100);
```

Float is fine for infrequent calculations (once per second). Avoid it in tight loops or ISRs.

---

## 13. Stack Overflow (Silent Crashes)

On a Controllino MEGA (8KB SRAM), stack and heap grow toward each other. When they collide, you get random resets and corrupted variables with no error message.

Check free memory at runtime:
```cpp
// Paste this helper anywhere in your sketch (AVR only)
extern int __heap_start, *__brkval;
int freeMemory() {
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

// In loop():
Serial.println(freeMemory());  // watch this number — if it drops toward 0, you have a problem
```

If you consistently see < 200 bytes free, reduce global array sizes and stop using the `String` class.

---

## 14. Forgetting `pinMode` for Outputs

```cpp
// Forgot: pinMode(8, OUTPUT);
digitalWrite(8, HIGH);  // pin stays in high-impedance input mode — does nothing
```

Always set `pinMode` in `setup()` for every pin you use.
