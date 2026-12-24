#include <Wire.h>
#include <U8g2lib.h>  // biblioteca "U8g2", de oliver
#include <DistanceSensor.h>
#include <RobotFace.h>

const bool USE_SENSOR = true;  // false = troca de expressão sozinho

// Display
const int SDA_PIN = 32;
const int SCL_PIN = 33;
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

// Sensor de distância
const int TRIGGER = 27;
const int ECHO = 34;
DistanceSensor sensor(TRIGGER, ECHO);

RobotFace face(display);
unsigned long nextMood = 4000;  // quando trocar de expressão

void setup() {
  sensor.begin();
  display.begin();
}

void loop() {
  unsigned long now = millis();

  updateMood(now);
  face.update(now);

  display.clearBuffer();
  face.draw();
  display.sendBuffer();

  delay(20);
}

void updateMood(unsigned long now) {
  if (USE_SENSOR) {
    float distance = sensor.readCm();

    if (distance < 30) {
      face.setMood(RobotFace::ANGRY);    // perto demais!
    } else if (distance < 90) {
      face.setMood(RobotFace::HAPPY);
    } else {
      face.setMood(RobotFace::SERIOUS);  // ninguém por perto
    }
  } else if (now >= nextMood) {
    face.cycleMood();
    nextMood = now + 4000;
  }
}
