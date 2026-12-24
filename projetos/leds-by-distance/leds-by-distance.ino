#include <DistanceSensor.h>

const int TRIGGER = 27, ECHO = 34;
DistanceSensor sensor(TRIGGER, ECHO);

const int LEDS_OK[] = {17, 18};
const int LEDS_ATTENTION[] = {19, 21};
const int LEDS_DANGER[] = {22, 23};

void setup() {
  Serial.begin(115200);
  setupLedPins();

  sensor.begin();
}

void loop() {
  float distance = sensor.readCm();

  setLeds(LEDS_OK, 2, distance > 80);
  setLeds(LEDS_ATTENTION, 2, distance <= 80 && distance > 40);
  setLeds(LEDS_DANGER, 2, distance <= 40);

  delay(200);
}

void setLeds(const int* leds, int total, bool ligado) {
  for (int i = 0; i < total; i++) {
    digitalWrite(leds[i], ligado);
  }
}

void setupLedPins() {
  for(int led : LEDS_OK) {
    pinMode(led, OUTPUT);
  }

  for(int led : LEDS_ATTENTION) {
    pinMode(led, OUTPUT);
  }

  for(int led : LEDS_DANGER) {
    pinMode(led, OUTPUT);
  }
}
