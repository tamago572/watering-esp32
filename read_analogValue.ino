#include <Arduino.h>

#define HUMIDITY_SENSOR_PIN 1

void setup() {
  Serial.begin(115200);
  pinMode(HUMIDITY_SENSOR_PIN, INPUT);

  int sensorValue = analogRead(HUMIDITY_SENSOR_PIN);
  Serial.print("Analog value: ");
  Serial.println(sensorValue);
}
