// Multiple independent timers running simultaneously.
// Haunted house analogy: fog on 5s/off 10s, strobe flashing at 200ms,
// status message every 2s — all at once, no delay().

// Pin definitions — replace with CONTROLLINO_* pins on real hardware
const int FOG_PIN    = 8;
const int STROBE_PIN = 9;

// Fog: ON for 5 seconds, OFF for 10 seconds
unsigned long fogTimer     = 0;
bool fogOn                 = false;
const unsigned long FOG_ON_MS  = 5000;
const unsigned long FOG_OFF_MS = 10000;

// Strobe: toggle every 200ms
unsigned long strobeTimer  = 0;
bool strobeState           = false;
const unsigned long STROBE_MS = 200;

// Status print: every 2 seconds
unsigned long statusTimer  = 0;
const unsigned long STATUS_MS = 2000;

void setup() {
  pinMode(FOG_PIN, OUTPUT);
  pinMode(STROBE_PIN, OUTPUT);
  Serial.begin(115200);
  fogTimer = millis();  // start all timers now
  strobeTimer = millis();
  statusTimer = millis();
}

void loop() {
  unsigned long now = millis();

  // --- Fog timer ---
  if (fogOn && now - fogTimer >= FOG_ON_MS) {
    fogOn = false;
    fogTimer = now;
    digitalWrite(FOG_PIN, LOW);
  } else if (!fogOn && now - fogTimer >= FOG_OFF_MS) {
    fogOn = true;
    fogTimer = now;
    digitalWrite(FOG_PIN, HIGH);
  }

  // --- Strobe timer ---
  if (now - strobeTimer >= STROBE_MS) {
    strobeTimer = now;
    strobeState = !strobeState;
    digitalWrite(STROBE_PIN, strobeState ? HIGH : LOW);
  }

  // --- Status print ---
  if (now - statusTimer >= STATUS_MS) {
    statusTimer = now;
    Serial.print("Fog: ");
    Serial.print(fogOn ? "ON" : "OFF");
    Serial.print("  Strobe: ");
    Serial.println(strobeState ? "ON" : "OFF");
  }
}
