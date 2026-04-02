// Controllino MAXI/MEGA basic template.
// Demonstrates: digital input, relay output, analog read, serial debug, RTC.
// Compile with FQBN: Controllino:avr:controllino_maxi or controllino_mega

#include <Controllino.h>

// --- Timing ---
unsigned long lastStatus = 0;
const unsigned long STATUS_INTERVAL = 2000;

void setup() {
  Serial.begin(115200);

  // Digital outputs — transistor driven, 24V rated
  pinMode(CONTROLLINO_D0, OUTPUT);
  pinMode(CONTROLLINO_D1, OUTPUT);

  // Relay outputs — mechanical, for higher-voltage loads
  pinMode(CONTROLLINO_R0, OUTPUT);
  pinMode(CONTROLLINO_R1, OUTPUT);

  // Digital inputs — 24V tolerant
  pinMode(CONTROLLINO_I0, INPUT);
  pinMode(CONTROLLINO_I1, INPUT);

  // Analog inputs are INPUT by default — no pinMode needed for analogRead

  // RTC init — 0 = don't reset time
  Controllino_RTC_init(0);

  Serial.println("Controllino ready.");
}

void loop() {
  unsigned long now = millis();

  // --- Read digital input, mirror to relay ---
  int triggerIn = digitalRead(CONTROLLINO_I0);
  digitalWrite(CONTROLLINO_R0, triggerIn);  // relay follows input

  // --- Read analog input (0–10V → 0–1023) ---
  int rawAnalog = analogRead(CONTROLLINO_A0);
  float voltage = (float)rawAnalog * 10.0f / 1023.0f;

  // --- Status report every 2 seconds ---
  if (now - lastStatus >= STATUS_INTERVAL) {
    lastStatus = now;

    Serial.print("Time: ");
    Serial.print(Controllino_GetHour());
    Serial.print(":");
    if (Controllino_GetMinute() < 10) Serial.print("0");
    Serial.print(Controllino_GetMinute());
    Serial.print("  I0=");
    Serial.print(triggerIn);
    Serial.print("  A0=");
    Serial.print(voltage, 2);
    Serial.println("V");
  }
}
