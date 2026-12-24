#include <Wire.h>
#include <U8g2lib.h>  // biblioteca "U8g2", de oliver
#include <DistanceSensor.h>
#include <RobotFace.h>
#include <WalkingBuddy.h>

// Display
const int SDA_PIN = 32;
const int SCL_PIN = 33;
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

// Sensor de distância
const int TRIGGER = 27;
const int ECHO = 34;
DistanceSensor sensor(TRIGGER, ECHO);

// Distâncias em cm
const int ARRIVE_CM = 30;  // mais perto que isso: alguém chegou
const int LEAVE_CM = 40;   // mais longe que isso: foi embora

RobotFace face(display);
WalkingBuddy buddy(display, face);

// Presença
bool someoneNear = false;
unsigned long arrivedAt = 0;
unsigned long lastSeen = 0;
unsigned long lastRead = 0;

void setup() {
  sensor.begin();
  display.begin();
}

void loop() {
  unsigned long now = millis();

  updatePresence(now);
  updateMood(now);
  face.update(now);
  buddy.update(now, someoneNear);

  display.clearBuffer();
  buddy.draw();
  display.sendBuffer();

  delay(10);
}

void updatePresence(unsigned long now) {
  if (now - lastRead < 60) return;  // o sensor precisa de um descanso
  lastRead = now;

  float distance = sensor.readCm();
  int limit = someoneNear ? LEAVE_CM : ARRIVE_CM;

  if (distance < limit) {
    lastSeen = now;
    if (!someoneNear) {
      someoneNear = true;
      arrivedAt = now;
    }
  } else if (now - lastSeen > 1000) {
    someoneNear = false;
  }
}

void updateMood(unsigned long now) {
  if (!someoneNear) {
    if (buddy.isZoomedOut()) face.setMood(RobotFace::HAPPY);
    return;
  }

  unsigned long timeHere = now - arrivedAt;
  if (timeHere < 5500) {
    face.setMood(RobotFace::HAPPY);
  } else if (timeHere < 9500) {
    face.setMood(RobotFace::SERIOUS);
  } else {
    face.setMood(RobotFace::ANGRY);
  }
}
