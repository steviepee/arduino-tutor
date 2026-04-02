# Toolchain & Workflow

---

## Arduino IDE vs arduino-cli vs PlatformIO

| Tool | When to Use |
|---|---|
| Arduino IDE 2.x | Simplest GUI, good for learning, built-in serial monitor and plotter |
| arduino-cli | Command-line, scriptable, great for CI or when working in VS Code |
| PlatformIO | Most powerful — dependency management, multiple envs, better library control |

You already have the Arduino IDE. That's fine for now. arduino-cli is useful once you're comfortable.

---

## arduino-cli Cheat Sheet

```bash
# Install a board platform
arduino-cli core update-index
arduino-cli core install arduino:avr          # Arduino Uno/Mega boards
arduino-cli core install Controllino:avr      # Controllino boards

# List connected boards
arduino-cli board list

# Compile a sketch
arduino-cli compile --fqbn controllino:avr:controllino_maxi ./MySketch

# Upload to board
arduino-cli upload --fqbn controllino:avr:controllino_maxi \
  --port /dev/ttyACM0 ./MySketch

# Compile + upload in one step
arduino-cli compile --fqbn controllino:avr:controllino_maxi \
  --port /dev/ttyACM0 --upload ./MySketch

# Install a library
arduino-cli lib install "PubSubClient"
arduino-cli lib install "ArduinoJson"

# Search libraries
arduino-cli lib search modbus

# Open serial monitor
arduino-cli monitor --port /dev/ttyACM0 --config baudrate=115200

# List installed libraries
arduino-cli lib list
```

**Common FQBNs:**
```
arduino:avr:uno
arduino:avr:mega              (Arduino Mega 2560)
Controllino:avr:controllino_maxi
Controllino:avr:controllino_mega
```

---

## Sketch File Structure

A sketch is a folder with the same name as the main `.ino` file:

```
MySketch/
├── MySketch.ino       ← main file, must match folder name
├── Effects.h          ← your header files
├── Effects.cpp        ← your implementation files
└── Config.h           ← constants, pin definitions
```

The Arduino IDE merges `.ino` files in the same folder, so you can split large sketches across multiple `.ino` files — but proper `.h`/`.cpp` pairs are better practice.

---

## Splitting Code into .h / .cpp Files

**Config.h** — pin definitions and constants:
```cpp
#pragma once

// Pin definitions
#define FOG_PIN       CONTROLLINO_R0
#define STROBE_PIN    CONTROLLINO_D0
#define PIR_PIN       CONTROLLINO_I0

// Timing constants
#define FOG_DURATION_MS    3000
#define EFFECT_COOLDOWN_MS 10000
```

**Effects.h** — class/function declarations:
```cpp
#pragma once
#include <Arduino.h>

class Effect {
public:
  Effect(uint8_t pin, unsigned long duration);
  void trigger();
  void update();
  bool isActive() const;

private:
  uint8_t _pin;
  unsigned long _duration;
  unsigned long _startTime;
  bool _active;
};
```

**Effects.cpp** — implementation:
```cpp
#include "Effects.h"

Effect::Effect(uint8_t pin, unsigned long duration)
  : _pin(pin), _duration(duration), _active(false), _startTime(0) {
  pinMode(_pin, OUTPUT);
}

void Effect::trigger() {
  _active = true;
  _startTime = millis();
  digitalWrite(_pin, HIGH);
}

void Effect::update() {
  if (_active && millis() - _startTime >= _duration) {
    _active = false;
    digitalWrite(_pin, LOW);
  }
}

bool Effect::isActive() const { return _active; }
```

**MySketch.ino:**
```cpp
#include "Config.h"
#include "Effects.h"

Effect fog(FOG_PIN, FOG_DURATION_MS);

void setup() {
  Serial.begin(115200);
}

void loop() {
  fog.update();
  if (digitalRead(PIR_PIN) == HIGH && !fog.isActive()) {
    fog.trigger();
  }
}
```

---

## Debugging Without a Debugger

AVR-based Arduino/Controllino has no on-chip debugger. Your tools:

**Serial print debugging:**
```cpp
Serial.print("state=");
Serial.println(currentState);
Serial.print("millis=");
Serial.println(millis());
```

**Conditional debug output:**
```cpp
#define DEBUG 1  // set to 0 to disable all debug output

#if DEBUG
  #define DBG(x) Serial.println(x)
  #define DBGF(fmt, ...) { char _buf[64]; snprintf(_buf, 64, fmt, __VA_ARGS__); Serial.println(_buf); }
#else
  #define DBG(x)
  #define DBGF(fmt, ...)
#endif

// Usage:
DBG("Setup complete");
DBGF("Pin %d = %d", FOG_PIN, digitalRead(FOG_PIN));
```

**Arduino IDE Serial Plotter:** Tools → Serial Plotter
Plots numeric values from Serial in real time. Useful for analog signals:
```cpp
Serial.print("voltage:");
Serial.print(voltage);
Serial.print(",current:");
Serial.println(current);
```

**LED as a debug indicator:**
```cpp
digitalWrite(LED_BUILTIN, HIGH);  // "I got here"
delay(100);
digitalWrite(LED_BUILTIN, LOW);
```

---

## Memory Usage

Check your sketch's memory usage in the Arduino IDE compile output:
```
Sketch uses 12,345 bytes (4%) of program storage space.
Global variables use 987 bytes (12%) of dynamic memory, leaving 7,205 bytes for local variables.
```

- **Program storage (flash):** Can fill to ~90% safely. 256KB on ATmega2560.
- **Dynamic memory (SRAM):** Keep well below 75%. At 8KB, that's ~6KB for globals.
  If you see > 80%, expect random crashes from stack/heap collisions.

To reduce SRAM usage:
- Move string literals to PROGMEM
- Replace `String` with `char[]`
- Reduce global array sizes
- Use `uint8_t` instead of `int` for small counters

---

## avr-objdump (Advanced)

Inspect what the compiler actually generated:
```bash
# Disassemble a compiled .elf file
avr-objdump -d MySketch.ino.elf | less

# Show symbol sizes (find what's eating memory)
avr-nm --size-sort MySketch.ino.elf | tail -20
```

Find the .elf file in your temp build directory (shown in IDE verbose output).
