#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <RobotFace.h>

// Boneco que passeia pela tela. Quando percebe alguém, a câmera dá zoom no rosto dele
class WalkingBuddy {
 public:
  WalkingBuddy(U8G2& u8g2, RobotFace& robotFace) : display(u8g2), face(robotFace) {}

  // Chame uma vez por loop(), com o millis() e se há alguém por perto
  void update(unsigned long currentTime, bool someoneNear) {
    int elapsed = currentTime - now;  // tempo desde o último quadro
    now = currentTime;

    if (someoneNear && !noticing) noticedAt = now;
    noticing = someoneNear;

    updateAction(elapsed);
    updateCamera(elapsed);
  }

  void draw() {
    if (progress < 1) drawBody();
    face.draw(headX + faceShift(), headY, zoom);
  }

  // true quando o boneco aparece inteiro, sem nenhum zoom
  bool isZoomedOut() { return progress == 0; }

 private:
  // O que o boneco pode fazer
  enum Action { WALK, LOOK, SCRATCH, JUMP, NOTICE };

  static const int NOTICE_MS = 600;  // susto antes do zoom
  static const int ZOOM_MS = 900;    // duração do zoom

  U8G2& display;
  RobotFace& face;

  unsigned long now = 0;
  bool noticing = false;
  unsigned long noticedAt = 0;

  Action action = WALK;
  unsigned long actionStart = 0;
  unsigned long actionEnd = 3000;
  float walkerX = 30;
  int direction = 1;  // 1 = direita, -1 = esquerda

  // Câmera
  float progress = 0;  // 0 = boneco inteiro, 1 = só o rosto
  float zoom = 0.1;    // tamanho do rosto: 0.1 = pequeno, 1 = tela cheia
  int headX = 30, headY = 18;

  // ---------- Comportamento ----------

  void updateAction(int elapsed) {
    if (noticing || progress > 0) {
      action = NOTICE;  // para tudo e olha para a pessoa
      actionEnd = now + 500;
      return;
    }

    if (now >= actionEnd) chooseAction();

    if (action == WALK) {
      walkerX += direction * elapsed * 0.035;
      if (walkerX > 112) direction = -1;
      if (walkerX < 16) direction = 1;
    }
  }

  void chooseAction() {
    if (action == WALK) {
      action = (Action)random(LOOK, JUMP + 1);  // sorteia: olhar, coçar ou pular
      actionEnd = now + 2400;
    } else {
      action = WALK;
      direction = random(2) == 0 ? 1 : -1;
      actionEnd = now + random(1500, 4000);
    }
    actionStart = now;
  }

  void updateCamera(int elapsed) {
    float step = (float)elapsed / ZOOM_MS;

    if (!noticing) {
      progress -= step;  // foi embora: afasta
    } else if (now - noticedAt > NOTICE_MS) {
      progress += step;  // chegou: aproxima
    }
    progress = constrain(progress, 0.0f, 1.0f);

    // Começa e termina devagar
    float smooth = progress * progress * (3 - 2 * progress);

    zoom = 0.1 * pow(10, smooth);
    headX = walkerX + (64 - walkerX) * smooth;
    headY = 18 + (32 - 18) * smooth - jumpHeight();
  }

  int jumpHeight() {
    if (action != JUMP) return 0;
    return fabs(sin((now - actionStart) * PI / 600)) * 9;
  }

  // Para que lado o rosto está virado
  int faceShift() {
    if (action == WALK) return 2 * direction;
    if (action == LOOK) return (now - actionStart) / 600 % 2 == 0 ? -2 : 2;
    return 0;
  }

  // ---------- Desenho ----------

  void drawBody() {
    int radius = lround(74 * zoom);
    display.drawCircle(headX, headY, radius);  // cabeça
    display.drawCircle(headX, headY, radius - 1);

    // As medidas abaixo são contadas a partir do centro da cabeça
    drawLimb(0, 7, 0, 24);  // corpo

    if (action == WALK) {
      int swing = sin(walkerX * 0.2) * 8;
      drawLimb(0, 11, -swing, 20);
      drawLimb(0, 11, swing, 20);
      drawLimb(0, 24, swing, 40);
      drawLimb(0, 24, -swing, 40);
    } else {
      drawLimb(0, 24, -4, 40);  // pernas paradas
      drawLimb(0, 24, 4, 40);
      drawArms();
    }

    int groundY = headY + (43 + jumpHeight()) * zoom * 10;
    if (groundY < 64) {
      display.drawHLine(0, groundY, 128);
    }

    if (noticing && progress == 0) {  // "!" de susto
      display.drawBox(headX + 12, 3, 2, 8);
      display.drawBox(headX + 12, 13, 2, 2);
    }
  }

  void drawArms() {
    if (action == SCRATCH) {
      int rub = now / 120 % 2 == 0 ? 0 : 3;  // mão sobe e desce
      drawLimb(0, 11, -6, 20);
      drawLimb(0, 11, 13, 7);
      drawLimb(13, 7, 8, -5 + rub);
    } else if (action == JUMP) {
      drawLimb(0, 11, -11, 4);  // braços para cima
      drawLimb(0, 11, 11, 4);
    } else {
      drawLimb(0, 11, -6, 20);
      drawLimb(0, 11, 6, 20);
    }
  }

  // Linha grossa que cresce com o zoom e ignora o que fica fora da tela
  void drawLimb(int x1, int y1, int x2, int y2) {
    float size = zoom * 10;
    int thickness = 2 * size;
    int steps = max(abs(x2 - x1), abs(y2 - y1)) * size;

    for (int i = 0; i <= steps; i++) {
      float part = (float)i / steps;
      int x = headX + (x1 + (x2 - x1) * part) * size - thickness / 2;
      int y = headY + (y1 + (y2 - y1) * part) * size;
      if (x >= 0 && x < 128 && y >= 0 && y < 64) {
        display.drawBox(x, y, thickness, thickness);
      }
    }
  }
};
