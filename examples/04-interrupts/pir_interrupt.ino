// PIR motion sensor triggering an effect via hardware interrupt.
// The ISR fires immediately when motion is detected — no polling delay.
// The flag pattern keeps the ISR short and safe.

const int PIR_PIN    = 2;  // must be an interrupt-capable pin (2 or 3 on Uno/Mega)
const int EFFECT_PIN = 8;

volatile bool motionFlag = false;  // volatile: modified in ISR, read in loop()

unsigned long effectStart = 0;
bool effectRunning        = false;
const unsigned long EFFECT_DURATION_MS = 3000;

void motionISR() {
  // Keep this tiny. No delay, no Serial, no millis().
  motionFlag = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);        // PIR typically drives HIGH on detection
  pinMode(EFFECT_PIN, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionISR, RISING);
  Serial.println("Waiting for motion...");
}

void loop() {
  unsigned long now = millis();

  // Handle motion flag — this is where the real work happens
  if (motionFlag) {
    motionFlag = false;  // clear flag before acting (prevents missed interrupts)
    if (!effectRunning) {
      effectRunning = true;
      effectStart = now;
      digitalWrite(EFFECT_PIN, HIGH);
      Serial.println("Motion! Effect started.");
    }
  }

  // Turn off effect after duration
  if (effectRunning && now - effectStart >= EFFECT_DURATION_MS) {
    effectRunning = false;
    digitalWrite(EFFECT_PIN, LOW);
    Serial.println("Effect ended.");
  }
}
