// Haunted house room controller — finite state machine.
// Manages a full sequence: idle → triggered → effects running → cooldown.
// Non-blocking throughout. Add more effects to each state as needed.
//
// Replace pin constants with CONTROLLINO_* aliases when running on real hardware.

// --- Pin Definitions ---
const int PIR_PIN    = 2;
const int FOG_PIN    = 8;
const int LIGHT_PIN  = 9;
const int SCARE_PIN  = 10;  // e.g. pneumatic pop-up, motor, solenoid

// --- Timing ---
const unsigned long EFFECT_DURATION_MS  = 5000;   // how long effects run
const unsigned long COOLDOWN_DURATION_MS = 15000;  // reset delay before re-triggering

// --- State Machine ---
enum State : uint8_t {
  IDLE,
  TRIGGERED,
  EFFECTS_RUNNING,
  COOLDOWN
};

State currentState = IDLE;
unsigned long stateEnteredAt = 0;

// Helper: time spent in current state
unsigned long timeInState() {
  return millis() - stateEnteredAt;
}

// Helper: transition to new state
void enterState(State next) {
  currentState = next;
  stateEnteredAt = millis();
}

// --- Effect Control ---
void startEffects() {
  digitalWrite(FOG_PIN, HIGH);
  digitalWrite(LIGHT_PIN, HIGH);
  digitalWrite(SCARE_PIN, HIGH);
  Serial.println("Effects ON");
}

void stopEffects() {
  digitalWrite(FOG_PIN, LOW);
  digitalWrite(LIGHT_PIN, LOW);
  digitalWrite(SCARE_PIN, LOW);
  Serial.println("Effects OFF");
}

// --- Setup ---
void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(FOG_PIN, OUTPUT);
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(SCARE_PIN, OUTPUT);
  enterState(IDLE);
  Serial.println("Room controller ready.");
}

// --- Main Loop ---
void loop() {
  switch (currentState) {

    case IDLE:
      // Wait for PIR trigger
      if (digitalRead(PIR_PIN) == HIGH) {
        Serial.println("Motion detected — triggering");
        enterState(TRIGGERED);
      }
      break;

    case TRIGGERED:
      // Start all effects, immediately transition to running state
      startEffects();
      enterState(EFFECTS_RUNNING);
      break;

    case EFFECTS_RUNNING:
      // Wait for effect duration, then shut down
      if (timeInState() >= EFFECT_DURATION_MS) {
        stopEffects();
        enterState(COOLDOWN);
        Serial.println("Entering cooldown");
      }
      break;

    case COOLDOWN:
      // Block re-triggering for cooldown period
      if (timeInState() >= COOLDOWN_DURATION_MS) {
        enterState(IDLE);
        Serial.println("Ready for next trigger");
      }
      break;
  }

  // Add other non-blocking tasks here — heartbeat LED, serial commands, etc.
}
