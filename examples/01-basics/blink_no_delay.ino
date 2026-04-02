// Blink without delay — the first pattern to internalize.
// Equivalent to: setInterval(() => toggle(), 500) in JavaScript.
// Unlike delay(), other code in loop() keeps running.

const int LED = LED_BUILTIN;
const unsigned long INTERVAL = 500;  // milliseconds

unsigned long lastToggle = 0;
bool ledState = false;

void setup() {
  pinMode(LED, OUTPUT);
  Serial.begin(115200);
  Serial.println("Blink no delay — running");
}

void loop() {
  unsigned long now = millis();

  if (now - lastToggle >= INTERVAL) {
    lastToggle = now;
    ledState = !ledState;
    digitalWrite(LED, ledState ? HIGH : LOW);
    Serial.print("LED: ");
    Serial.println(ledState ? "ON" : "OFF");
  }

  // Anything else here runs every loop iteration — unblocked.
}
