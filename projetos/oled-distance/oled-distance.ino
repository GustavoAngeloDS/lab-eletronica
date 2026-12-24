#include <Wire.h>
#include <U8g2lib.h>

const int TRIGGER = 27, ECHO = 34;
const int SDA_PIN = 32;
const int SCL_PIN = 33;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

void setup() {
  Serial.begin(115200);

  pinMode(TRIGGER, OUTPUT);
  pinMode(ECHO, INPUT);

  display.begin();
  display.enableUTF8Print();
  display.setFont(u8g2_font_helvB12_tf);
}

void loop() {
  float distance = readDistance();

  display.clearBuffer();
  if(distance == 999) {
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

float readDistance() {
  digitalWrite(TRIGGER, LOW);
  delayMicroseconds(2);
  
  digitalWrite(TRIGGER, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIGGER, LOW);

  long tempo = pulseIn(ECHO, HIGH, 25000);
  if (tempo == 0) return 999;

  return tempo * 0.0343 / 2;
}