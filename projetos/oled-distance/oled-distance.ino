#include <Wire.h>
#include <U8g2lib.h>
#include <DistanceSensor.h>

const int TRIGGER = 27, ECHO = 34;
DistanceSensor sensor(TRIGGER, ECHO);
const int SDA_PIN = 32;
const int SCL_PIN = 33;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

void setup() {
  Serial.begin(115200);

  sensor.begin();

  display.begin();
  display.enableUTF8Print();
  display.setFont(u8g2_font_helvB12_tf);
}

void loop() {
  float distance = sensor.readCm();

  display.clearBuffer();
  if(distance == DistanceSensor::NO_ECHO) {
    drawCentered("FAIL TO READ DISTANCE");
  } else {
    drawCentered(distance);
  }
  display.sendBuffer();
  delay(200);
}

void drawCentered(const char* text) {
  int x = (display.getDisplayWidth() - display.getUTF8Width(text)) / 2;
  int y = (display.getDisplayHeight() + display.getAscent()) / 2;
  display.drawUTF8(x, y, text);
}

void drawCentered(float value) {
  char text[20];
  snprintf(text, sizeof(text), "%.0f cm", value);
  drawCentered(text); 
}
