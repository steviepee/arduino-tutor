# Essential Patterns for Real Arduino Code

These are the building blocks you'll use constantly. Learn these before anything else.

---

## Pattern 1: Non-Blocking Timer

Replaces `delay()`. The core pattern for doing multiple things at once.

```cpp
// Timer for one recurring task
unsigned long lastToggle = 0;
const unsigned long TOGGLE_INTERVAL = 500;  // ms
bool ledState = false;

void loop() {
  unsigned long now = millis();

  if (now - lastToggle >= TOGGLE_INTERVAL) {
    lastToggle = now;
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
  }

  // Other tasks here — they run every loop, unblocked
}
```

**Multiple independent timers:**
```cpp
unsigned long lastFog = 0, lastLight = 0, lastSound = 0;

void loop() {
  unsigned long now = millis();

  if (now - lastFog >= 5000)   { lastFog = now;   triggerFog(); }
  if (now - lastLight >= 250)  { lastLight = now;  updateLights(); }
  if (now - lastSound >= 1000) { lastSound = now;  checkSoundTrigger(); }
}
```

---

## Pattern 2: Finite State Machine (FSM)

For sequences and modes. This is the backbone of haunted house logic.

```cpp
// States for a haunted house room sequence
enum State {
  IDLE,
  TRIGGERED,
  EFFECT_RUNNING,
  COOLDOWN
};

State currentState = IDLE;
unsigned long stateStart = 0;

void loop() {
  unsigned long now = millis();

  switch (currentState) {
    case IDLE:
      if (digitalRead(PIR_PIN) == HIGH) {
        currentState = TRIGGERED;
        stateStart = now;
      }
      break;

    case TRIGGERED:
      // Start effects
      digitalWrite(FOG_PIN, HIGH);
      digitalWrite(SCARE_LIGHT_PIN, HIGH);
      // Play sound via serial to sound board, etc.
      currentState = EFFECT_RUNNING;
      stateStart = now;
      break;

    case EFFECT_RUNNING:
      if (now - stateStart >= 4000) {  // 4 seconds of effects
        digitalWrite(FOG_PIN, LOW);
        digitalWrite(SCARE_LIGHT_PIN, LOW);
        currentState = COOLDOWN;
        stateStart = now;
      }
      break;

    case COOLDOWN:
      if (now - stateStart >= 10000) {  // 10 second reset delay
        currentState = IDLE;
      }
      break;
  }
}
```

---

## Pattern 3: Button Debounce

Mechanical buttons bounce — they rapidly toggle HIGH/LOW for ~10ms when pressed.
Without debouncing, one press fires many events.

```cpp
const int BUTTON_PIN = 2;
const unsigned long DEBOUNCE_MS = 50;

int lastReading = HIGH;       // INPUT_PULLUP means HIGH = unpressed
int buttonState = HIGH;
unsigned long lastChangeTime = 0;

void loop() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastChangeTime = millis();
    lastReading = reading;
  }

  if (millis() - lastChangeTime > DEBOUNCE_MS) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        // Button just pressed (LOW with INPUT_PULLUP)
        onButtonPress();
      }
    }
  }
}
```

---

## Pattern 4: ISR with Flag

For hardware interrupts — motion sensors, external triggers, etc.

```cpp
const int TRIGGER_PIN = 3;
volatile bool motionDetected = false;

void motionISR() {
  motionDetected = true;  // Only this — nothing else in the ISR
}

void setup() {
  pinMode(TRIGGER_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TRIGGER_PIN), motionISR, RISING);
}

void loop() {
  if (motionDetected) {
    motionDetected = false;    // Clear flag first
    handleMotion();            // Then handle
  }
}
```

---

## Pattern 5: Serial Command Parser

For receiving commands from Raspberry Pi or a serial terminal.

```cpp
char inputBuffer[64];
uint8_t bufIndex = 0;

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || bufIndex >= sizeof(inputBuffer) - 1) {
      inputBuffer[bufIndex] = '\0';  // null terminate
      processCommand(inputBuffer);
      bufIndex = 0;
    } else {
      inputBuffer[bufIndex++] = c;
    }
  }
}

void processCommand(const char* cmd) {
  if (strcmp(cmd, "FOG_ON") == 0)  digitalWrite(FOG_PIN, HIGH);
  if (strcmp(cmd, "FOG_OFF") == 0) digitalWrite(FOG_PIN, LOW);
  if (strncmp(cmd, "PWM:", 4) == 0) {
    int val = atoi(cmd + 4);  // parse number after "PWM:"
    analogWrite(PWM_PIN, val);
  }
}
```

---

## Pattern 6: Struct for Related Data

Group related variables — cleaner than a pile of globals.

```cpp
struct Effect {
  uint8_t pin;
  bool active;
  unsigned long startTime;
  unsigned long duration;
};

Effect fogMachine = { FOG_PIN, false, 0, 3000 };
Effect strobeLight = { STROBE_PIN, false, 0, 500 };

void triggerEffect(Effect& e) {
  e.active = true;
  e.startTime = millis();
  digitalWrite(e.pin, HIGH);
}

void updateEffect(Effect& e) {
  if (e.active && millis() - e.startTime >= e.duration) {
    e.active = false;
    digitalWrite(e.pin, LOW);
  }
}

void loop() {
  updateEffect(fogMachine);
  updateEffect(strobeLight);
}
```

---

## Pattern 7: PROGMEM for String Constants

Large string tables eat SRAM. Store them in flash instead.

```cpp
#include <avr/pgmspace.h>

const char STR_READY[] PROGMEM = "System ready";
const char STR_TRIGGERED[] PROGMEM = "Motion detected";

char buf[32];

void printFromFlash(const char* pgmStr) {
  strcpy_P(buf, pgmStr);
  Serial.println(buf);
}

// Usage:
printFromFlash(STR_READY);
```

Use this when you have many status strings. Each `Serial.println("literal")` actually copies the string to SRAM first — PROGMEM avoids that.
