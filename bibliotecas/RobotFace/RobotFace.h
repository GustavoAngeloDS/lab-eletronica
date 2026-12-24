#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

// Rosto de robô que pisca, olha para os lados e muda de expressão
class RobotFace {
 public:
  enum Mood { HAPPY, SERIOUS, SURPRISED, ANGRY };

  RobotFace(U8G2& u8g2) : display(u8g2) {}

  void setMood(Mood newMood) { mood = newMood; }

  // Passa para a próxima expressão e, depois da última, volta à primeira
  void cycleMood() { mood = (Mood)((mood + 1) % 4); }

  // true mantém os olhos fechados, como dormindo
  void setEyesClosed(bool value) { eyesClosed = value; }

  // Mexe as pupilas e pisca. Chame uma vez por loop(), com o millis()
  void update(unsigned long now) {
    updatePupils(now);
    updateBlink(now);
  }

  // x e y são o centro do rosto. newZoom: 1 = tela cheia, 0.1 = bem pequeno
  void draw(int x = 64, int y = 32, float newZoom = 1) {
    zoom = newZoom;
    drawEye(x - scaled(28), y - scaled(8), 1);
    drawEye(x + scaled(28), y - scaled(8), -1);
    drawMouth(x, y);
  }

 private:
  U8G2& display;
  Mood mood = HAPPY;
  float zoom = 1;

  float pupilX = 0, pupilY = 0;    // onde a pupila está
  int targetX = 0, targetY = 0;    // para onde ela vai
  unsigned long nextLook = 0;      // quando olhar para outro lado
  unsigned long nextBlink = 2000;  // quando piscar
  bool blinking = false;           // no meio de uma piscada?
  bool eyesClosed = false;         // dormindo?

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

  void updateBlink(unsigned long now) {
    blinking = now >= nextBlink;
    if (now >= nextBlink + 150) {
      nextBlink = now + random(2000, 5000);
    }
  }

  // Converte uma medida do rosto em tela cheia para o zoom atual
  int scaled(float value) { return lround(value * zoom); }

  // side diz para que lado fica o nariz: 1 = direita, -1 = esquerda
  void drawEye(int x, int y, int side) {
    int size = scaled(28);
    int left = x - size / 2;

    if (blinking || eyesClosed) {
      display.drawBox(left, y - scaled(1), size, max(1, scaled(3)));
    } else if (zoom < 0.3) {
      display.drawBox(left, y - size / 2, size, size);  // olho pequeno
    } else {
      display.drawRBox(left, y - size / 2, size, size, scaled(10));
      display.setDrawColor(0);  // 0 = apaga
      int radius = scaled(mood == SURPRISED ? 3 : 6);
      display.drawDisc(x + scaled(pupilX), y + scaled(pupilY), radius);
      display.setDrawColor(1);  // 1 = acende
    }

    if (zoom < 0.3) return;  // pequeno demais para ter sobrancelha

    if (mood == ANGRY) {
      drawAngryBrow(x, y, side);
    } else {
      int height = scaled(mood == SURPRISED ? 24 : 19);
      display.drawBox(x - scaled(12), y - height, scaled(24), scaled(3));
    }
  }

  void drawAngryBrow(int x, int y, int side) {
    int outer = x - scaled(14) * side;  // ponta de fora
    int inner = x + scaled(14) * side;  // ponta perto do nariz
    int top = y - scaled(21);

    // Apaga um triângulo no topo do olho
    display.setDrawColor(0);
    display.drawTriangle(outer, top, inner, top, inner, y - scaled(4));
    display.setDrawColor(1);

    // Linhas coladas formam uma sobrancelha grossa
    for (int i = 0; i < scaled(4); i++) {
      display.drawLine(outer, top + i, inner, top + scaled(10) + i);
    }
  }

  void drawMouth(int x, int y) {
    if (mood == HAPPY) {
      // metade de baixo do círculo: sorriso
      display.drawDisc(x, y + scaled(13), scaled(14), U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
    } else if (mood == SERIOUS) {
      display.drawBox(x - scaled(12), y + scaled(20), scaled(24), max(1, scaled(3)));
    } else if (mood == ANGRY) {
      // metade de cima do círculo: boca virada para baixo
      display.drawDisc(x, y + scaled(28), scaled(12), U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
    } else {
      display.drawDisc(x, y + scaled(21), scaled(8));  // surpreso: boca em "O"
    }
  }
};
