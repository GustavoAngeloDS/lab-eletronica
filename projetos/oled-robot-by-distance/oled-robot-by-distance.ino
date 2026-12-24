#include <Wire.h>
#include <U8g2lib.h>  // biblioteca "U8g2", de oliver

const bool USE_SENSOR = true;  // false = troca de expressão sozinho

// Display
const int SDA_PIN = 32;
const int SCL_PIN = 33;

// Sensor de distância
const int TRIGGER = 27;
const int ECHO = 34;

// Expressões
const int HAPPY = 0, SERIOUS = 1, SURPRISED = 2, ANGRY = 3;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

int mood = HAPPY;
float pupilX = 0, pupilY = 0;    // onde a pupila está
int targetX = 0, targetY = 0;    // para onde ela vai
unsigned long nextLook = 0;      // quando olhar para outro lado
unsigned long nextBlink = 2000;  // quando piscar
unsigned long nextMood = 4000;   // quando trocar de expressão

void setup() {
  pinMode(TRIGGER, OUTPUT);
  pinMode(ECHO, INPUT);
  display.begin();
}

void loop() {
  unsigned long now = millis();

  updateMood(now);
  updatePupils(now);
  bool closed = updateBlink(now);

  display.clearBuffer();
  drawEye(36, 24, closed);  // olho esquerdo
  drawEye(92, 24, closed);  // olho direito
  drawMouth();
  display.sendBuffer();

  delay(20);
}

// ---------- Comportamento ----------

void updateMood(unsigned long now) {
  if (USE_SENSOR) {
    float distance = readDistance();

    if (distance < 30) {
      mood = ANGRY;      // perto demais!
    } else if (distance < 90) {
      mood = HAPPY;
    } else {
      mood = SERIOUS;    // ninguém por perto
    }
  } else if (now >= nextMood) {
    mood = (mood + 1) % 4;  // 0, 1, 2, 3 e volta ao 0
    nextMood = now + 4000;
  }
}

void updatePupils(unsigned long now) {
  // De tempos em tempos, sorteia um novo lugar para olhar
  if (now >= nextLook) {
    targetX = random(-6, 7);
    targetY = random(-6, 7);
    nextLook = now + random(700, 2500);
  }

  // Anda 30% do caminho que falta
  pupilX += (targetX - pupilX) * 0.3;
  pupilY += (targetY - pupilY) * 0.3;
}

// Devolve true enquanto os olhos estão fechados
bool updateBlink(unsigned long now) {
  bool closed = now >= nextBlink;
  if (now >= nextBlink + 150) {
    nextBlink = now + random(2000, 5000);
  }
  return closed;
}

float readDistance() {
  digitalWrite(TRIGGER, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER, LOW);

  long tempo = pulseIn(ECHO, HIGH, 25000);
  if (tempo == 0) return 999;  // não houve eco

  return tempo * 0.0343 / 2;
}

// ---------- Desenho ----------

// x e y são o centro do olho
void drawEye(int x, int y, bool closed) {
  if (closed) {
    display.drawBox(x - 14, y - 1, 28, 3);
  } else {
    display.drawRBox(x - 14, y - 14, 28, 28, 10);  // parte branca

    int radius = mood == SURPRISED ? 3 : 6;
    display.setDrawColor(0);  // 0 = apaga
    display.drawDisc(x + (int)pupilX, y + (int)pupilY, radius);
    display.setDrawColor(1);  // 1 = acende
  }

  // A sobrancelha vem por último, para ficar por cima do olho
  if (mood == ANGRY) {
    drawAngryBrow(x);
  } else {
    int browY = mood == SURPRISED ? 0 : 5;
    display.drawBox(x - 12, browY, 24, 3);
  }
}

void drawAngryBrow(int x) {
  int side = x < 64 ? 1 : -1;  // para que lado fica o nariz
  int outer = x - 14 * side;   // ponta de fora
  int inner = x + 14 * side;   // ponta perto do nariz

  // Apaga um triângulo no topo do olho
  display.setDrawColor(0);
  display.drawTriangle(outer, 3, inner, 3, inner, 20);
  display.setDrawColor(1);

  // Quatro linhas coladas formam uma sobrancelha grossa
  for (int i = 0; i < 4; i++) {
    display.drawLine(outer, 3 + i, inner, 13 + i);
  }
}

void drawMouth() {
  if (mood == HAPPY) {
    // metade de baixo do círculo: sorriso
    display.drawDisc(64, 45, 14, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
  } else if (mood == SERIOUS) {
    display.drawBox(52, 52, 24, 3);  // linha reta
  } else if (mood == ANGRY) {
    // metade de cima do círculo: boca virada para baixo
    display.drawDisc(64, 60, 12, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  } else {
    display.drawDisc(64, 53, 8);     // surpreso: boca em "O"
  }
}