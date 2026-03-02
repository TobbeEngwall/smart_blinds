#include <Arduino.h>



void setup() {
  Serial.begin(115200);
  delay(3000);
  Serial.println("Serial OK");
}



void loop() {
  delay(1000);
  Serial.println("Loop");
}