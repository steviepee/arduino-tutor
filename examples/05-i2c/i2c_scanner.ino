// I2C Scanner — find all devices on the I2C bus.
// Run this whenever you add a new I2C device to verify the address.
// Common addresses: 0x27 (LCD), 0x3C (OLED), 0x68 (MPU6050/RTC), 0x76 (BME280)

#include <Wire.h>

void setup() {
  Wire.begin();
  Serial.begin(115200);
  while (!Serial);  // wait for serial on boards that need it (Leonardo, etc.)
  Serial.println("I2C Scanner");
  Serial.println("Scanning...");

  int found = 0;

  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("Found device at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
      found++;
    } else if (error == 4) {
      Serial.print("Unknown error at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
    }
  }

  if (found == 0) {
    Serial.println("No I2C devices found.");
    Serial.println("Check: power, wiring, pull-up resistors, SDA/SCL pins.");
  } else {
    Serial.print(found);
    Serial.println(" device(s) found.");
  }
}

void loop() {
  // Run once in setup. Reset board to re-scan.
}
