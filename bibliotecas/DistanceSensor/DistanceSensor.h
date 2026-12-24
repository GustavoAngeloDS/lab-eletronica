#pragma once
#include <Arduino.h>

// Sensor ultrassônico HC-SR04
class DistanceSensor {
 public:
  static constexpr float NO_ECHO = 999;  // valor devolvido quando não há eco

  DistanceSensor(int triggerPin, int echoPin)
      : trigger(triggerPin), echo(echoPin) {}

  // Chame no setup()
  void begin() {
    pinMode(trigger, OUTPUT);
    pinMode(echo, INPUT);
  }

  // Distância em centímetros
  float readCm() {
    digitalWrite(trigger, LOW);
    delayMicroseconds(2);

    digitalWrite(trigger, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigger, LOW);

    long time = pulseIn(echo, HIGH, 25000);  // em µs (microssegundos)
    if (time == 0) return NO_ECHO;

    // O som anda 0,0343 cm por µs. Divide por 2 porque é ida e volta.
    return time * 0.0343 / 2;
  }

 private:
  int trigger;
  int echo;
};
