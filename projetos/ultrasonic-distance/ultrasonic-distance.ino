#include <DistanceSensor.h>

const int TRIGGER = 27;
const int ECHO = 34;
DistanceSensor sensor(TRIGGER, ECHO);

void setup() {
  Serial.begin(115200);
  sensor.begin();
}

void loop() {
  Serial.printf("%.0f cm\n", sensor.readCm());
  delay(200);
}
