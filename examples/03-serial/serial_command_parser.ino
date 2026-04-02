// Serial command parser — receive text commands from RPi or terminal.
// Protocol: text commands terminated by newline (\n).
// Commands: FOG_ON, FOG_OFF, LIGHT:<0-255>, STATUS
//
// From Raspberry Pi Python:
//   ser.write(b"FOG_ON\n")
//   ser.write(b"LIGHT:128\n")

const int FOG_PIN   = 8;
const int LIGHT_PIN = 9;

char inputBuffer[64];
uint8_t bufIndex = 0;

void processCommand(const char* cmd) {
  Serial.print("CMD: ");
  Serial.println(cmd);

  if (strcmp(cmd, "FOG_ON") == 0) {
    digitalWrite(FOG_PIN, HIGH);
    Serial.println("ACK:FOG_ON");

  } else if (strcmp(cmd, "FOG_OFF") == 0) {
    digitalWrite(FOG_PIN, LOW);
    Serial.println("ACK:FOG_OFF");

  } else if (strncmp(cmd, "LIGHT:", 6) == 0) {
    // Parse integer after "LIGHT:"
    int brightness = atoi(cmd + 6);
    brightness = constrain(brightness, 0, 255);  // clamp to valid PWM range
    analogWrite(LIGHT_PIN, brightness);
    Serial.print("ACK:LIGHT:");
    Serial.println(brightness);

  } else if (strcmp(cmd, "STATUS") == 0) {
    Serial.print("STATUS:FOG=");
    Serial.print(digitalRead(FOG_PIN) ? "ON" : "OFF");
    Serial.print(",MILLIS=");
    Serial.println(millis());

  } else {
    Serial.print("ERR:UNKNOWN:");
    Serial.println(cmd);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(FOG_PIN, OUTPUT);
  pinMode(LIGHT_PIN, OUTPUT);
  Serial.println("Ready. Commands: FOG_ON, FOG_OFF, LIGHT:<0-255>, STATUS");
}

void loop() {
  // Non-blocking serial read — accumulate chars until newline
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (bufIndex > 0) {
        inputBuffer[bufIndex] = '\0';
        processCommand(inputBuffer);
        bufIndex = 0;
      }
    } else if (bufIndex < sizeof(inputBuffer) - 1) {
      inputBuffer[bufIndex++] = c;
    }
    // silently drop characters if buffer fills — command is malformed
  }
}
