#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <RobotFace.h>

// Boneco que passeia pela tela e inventa o que fazer.
// Quando percebe alguém, a câmera dá zoom no rosto dele.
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
    face.setEyesClosed(isAsleep() || action == STRETCH);
  }

  void draw() {
    if (progress < 1) {
      drawFloor();
      drawBody();
    }
    if (!isWalkingAway()) {  // de costas, o rosto não aparece
      face.draw(headX + faceShift(), headY, zoom);
    }
  }

  // true quando o boneco aparece inteiro, sem nenhum zoom
  bool isZoomedOut() { return progress == 0; }

 private:
  // O que o boneco pode fazer. De LOOK a SLEEP são as ações sorteadas nas pausas
  enum Action { WALK, NOTICE, LOOK, SCRATCH, JUMP, WAVE, DANCE, STRETCH, KICK, SIT, SLEEP };

  static const int NOTICE_MS = 600;  // susto antes do zoom
  static const int ZOOM_MS = 900;    // duração do zoom
  static const int KICK_MS = 900;    // momento em que o pé acerta a bola
  static const int LEFT_EDGE = 14, RIGHT_EDGE = 114;
  static const int HORIZON_Y = 48;   // linha onde o chão encontra a parede
  static const int DEPTH_PX = 40;    // quanto vale andar até o fundo, em pontos

  U8G2& display;
  RobotFace& face;

  unsigned long now = 0;
  bool noticing = false;
  unsigned long noticedAt = 0;

  Action action = LOOK;
  Action lastPause = LOOK;
  unsigned long actionStart = 0;
  unsigned long actionEnd = 1200;

  // Passeio
  float walkerX = 40;
  float depth = 0;  // 0 = perto da tela, 1 = lá no fundo
  float targetX = 40, targetDepth = 0;
  float speed = 30;    // pontos por segundo
  float stride = 0;    // em que parte do passo ele está
  int direction = 1;   // 1 = direita, -1 = esquerda

  // Câmera
  float progress = 0;  // 0 = boneco inteiro, 1 = só o rosto
  float zoom = 0.1;    // tamanho do rosto: 0.1 = pequeno, 1 = tela cheia
  int headX = 40, headY = 18;
  float exactHeadY = 18;  // sem arredondar, para o chão não tremer

  // ---------- Decisões ----------

  void updateAction(int elapsed) {
    if (noticing || progress > 0) {
      action = NOTICE;  // para tudo e olha para a pessoa
      actionEnd = now + 500;
      return;
    }

    if (action == WALK) walk(elapsed);
    if (now >= actionEnd) chooseNext();
  }

  void chooseNext() {
    if (action == WALK) {
      // No meio do caminho, às vezes muda de ideia em vez de parar
      if (chance(30)) startWalk();
      else startPause(randomPause());
    } else if (action == NOTICE && chance(50)) {
      startPause(WAVE);  // tchau!
    } else if (action != NOTICE && chance(25)) {
      startPause(randomPause());  // emenda outra ação
    } else {
      startWalk();
    }
  }

  void startWalk() {
    // Prefere voltar: 70% das vezes vai para o lado contrário
    int side = chance(70) ? -direction : direction;
    int room = side == 1 ? RIGHT_EDGE - walkerX : walkerX - LEFT_EDGE;
    if (room < 20) {
      side = -side;
      room = side == 1 ? RIGHT_EDGE - walkerX : walkerX - LEFT_EDGE;
    }

    if (chance(25)) {
      // Anda quase só para o fundo ou para a frente
      targetX = walkerX + random(-8, 9);
      targetX = constrain(targetX, (float)LEFT_EDGE, (float)RIGHT_EDGE);
      targetDepth = depth > 0.5 ? 0 : 1;
    } else {
      targetX = walkerX + side * random(15, room + 1);
      targetDepth = random(0, 101) / 100.0;
    }

    // Passeio lento, normal ou corrida
    if (chance(20)) speed = random(60, 85);
    else speed = random(15, 40);

    begin(WALK, random(1200, 5000));
  }

  void walk(int elapsed) {
    float dx = targetX - walkerX;
    float dDepth = targetDepth - depth;
    float distance = sqrt(dx * dx + dDepth * dDepth * DEPTH_PX * DEPTH_PX);
    float step = speed * elapsed / 1000;

    if (distance <= step || distance < 0.5) {
      actionEnd = now;  // chegou
      return;
    }

    walkerX += dx * step / distance;
    depth += dDepth * step / distance;
    stride += step * 0.2 / size();
    if (fabs(dx) > 1) direction = dx > 0 ? 1 : -1;
  }

  Action randomPause() {
    Action choice;
    do {
      choice = (Action)random(LOOK, SLEEP + 1);
      if (choice == SLEEP && chance(50)) choice = SIT;  // dormir é mais raro
    } while (choice == lastPause);  // não repete a última
    return choice;
  }

  void startPause(Action pause) {
    lastPause = pause;

    if (pause == JUMP) begin(JUMP, 600 * random(1, 5));  // 1 a 4 pulos
    else if (pause == KICK) {
      direction = walkerX < 64 ? 1 : -1;  // chuta para o lado com mais espaço
      begin(KICK, 2600);
    }
    else if (pause == STRETCH) begin(STRETCH, 1800);
    else if (pause == SLEEP) begin(SLEEP, random(5000, 9000));
    else begin(pause, random(1500, 4000));
  }

  void begin(Action newAction, unsigned long duration) {
    action = newAction;
    actionStart = now;
    actionEnd = now + duration;
  }

  bool chance(int percent) { return random(100) < percent; }

  // ---------- Câmera e postura ----------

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
    float start = 0.1 * size();
    float startY = standingY() + (crouch() - lift()) * size();

    zoom = start * pow(1 / start, smooth);
    headX = lround(walkerX + (64 - walkerX) * smooth);
    exactHeadY = startY + (32 - startY) * smooth;
    headY = lround(exactHeadY);
  }

  // Tempo desde o começo da ação atual
  unsigned long timeInAction() { return now - actionStart; }

  // Quanto mais no fundo, menor: 1 = tamanho normal, 0.6 = lá longe
  float size() { return 1 - 0.4 * depth; }

  // Altura da cabeça com o boneco em pé
  float standingY() { return 58 - 7 * depth - 40 * size(); }

  // Quanto o corpo sobe
  float lift() {
    if (action == JUMP) return fabs(sin(timeInAction() * PI / 600)) * 9;
    if (action == NOTICE && noticing && now - noticedAt < 300) {
      return sin((now - noticedAt) * PI / 300) * 5;  // pulinho de susto
    }
    return 0;
  }

  // Quanto o corpo desce, com os pés no chão
  float crouch() {
    if (action == WALK) return fabs(sin(stride));
    if (action == DANCE) return fabs(sin(timeInAction() * PI / 300)) * 2;
    if (action == SIT || action == SLEEP) return 14 * sitting();
    return 0;
  }

  // 0 = em pé, 1 = sentado. Senta no começo da ação e levanta no fim
  float sitting() {
    long sinceStart = timeInAction();
    long untilEnd = actionEnd - now;
    return constrain(min(sinceStart, untilEnd) / 400.0f, 0.0f, 1.0f);
  }

  bool isAsleep() { return action == SLEEP && sitting() == 1 && timeInAction() > 1200; }

  bool isWalkingAway() {
    return action == WALK && (targetDepth - depth) * DEPTH_PX > fabs(targetX - walkerX);
  }

  // Para que lado o rosto está virado
  int faceShift() {
    bool swap = timeInAction() / 600 % 2;
    if (action == LOOK) return swap ? 2 : -2;
    if (action == DANCE) return swap ? 1 : -1;
    if (action == KICK) return 2 * direction;
    if (action == WALK) {
      bool sideways = fabs(targetX - walkerX) > fabs(targetDepth - depth) * DEPTH_PX;
      return sideways ? 2 * direction : 0;
    }
    return 0;
  }

  // ---------- Desenho ----------

  void drawFloor() {
    float scale = zoom / (0.1 * size());
    int y = lround(exactHeadY + (HORIZON_Y - standingY() - (crouch() - lift()) * size()) * scale);
    if (y < 0 || y >= 64) return;

    // Deixa um vão em volta do boneco, para a linha não cruzar as pernas
    int gap = 120 * zoom;
    int left = headX - gap, right = headX + gap;
    if (left > 0) display.drawHLine(0, y, left);
    if (right < 128) display.drawHLine(right, y, 128 - right);
  }

  void drawBody() {
    int radius = lround(74 * zoom);
    display.drawCircle(headX, headY, radius);  // cabeça
    if (radius > 5) display.drawCircle(headX, headY, radius - 1);

    // As medidas são contadas a partir do centro da cabeça
    drawLimb(0, 7, 0, 24);  // corpo
    drawLegs();
    drawArms();

    if (action == KICK) drawBall();
    if (isAsleep()) drawSnore();

    if (noticing && progress == 0) {  // "!" de susto
      int x = headX + 12, y = standingY() - 15 * size();
      display.drawBox(x, y, 2, 8);
      display.drawBox(x, y + 10, 2, 2);
    }
  }

  void drawLegs() {
    float ground = 40 - crouch();  // onde o chão está

    if (action == WALK) {
      float swing = sin(stride) * (speed > 50 ? 11 : 8);  // correndo, passo maior
      drawLimb(0, 24, swing, ground);
      drawLimb(0, 24, -swing, ground);
    } else if (action == SIT || action == SLEEP) {
      float s = direction;
      float bend = sitting();
      drawBentLimb(0, 24, 3 + 7 * bend, 32 - 14 * bend, 4 + 10 * bend, ground, s);
      drawBentLimb(0, 24, -3 + 9 * bend, 32 - 12 * bend, -4 + 14 * bend, ground, s);
    } else if (action == DANCE) {
      int side = timeInAction() / 300 % 2 ? 1 : -1;  // chuta um pé de cada vez
      drawLimb(0, 24, -3 * side, ground);
      drawLimb(0, 24, 10 * side, ground - 5);
    } else if (action == KICK) {
      drawLimb(0, 24, -3 * direction, ground);
      drawLimb(0, 24, kickingFoot() * direction, ground - fabs(kickingFoot()) * 0.4);
    } else {
      drawLimb(0, 24, -4, ground);
      drawLimb(0, 24, 4, ground);
    }
  }

  // Posição do pé no chute: puxa para trás, acerta a bola e volta
  float kickingFoot() {
    long t = timeInAction();
    if (t < 400) return 3;
    if (t < 750) return 3 - 12 * (t - 400) / 350.0;
    if (t < KICK_MS) return -9 + 20 * (t - 750) / 150.0;
    if (t < KICK_MS + 400) return 11 - 8 * (t - KICK_MS) / 400.0;
    return 3;
  }

  void drawArms() {
    unsigned long t = timeInAction();

    if (action == WALK) {
      float swing = sin(stride) * 8;
      drawLimb(0, 11, -swing, speed > 50 ? 16 : 20);
      drawLimb(0, 11, swing, speed > 50 ? 16 : 20);
    } else if (action == SCRATCH) {
      int rub = t / 120 % 2 ? 3 : 0;  // mão sobe e desce
      drawLimb(0, 11, -6 * direction, 20);
      drawBentLimb(0, 11, 13, 7, 8, -5 + rub, direction);
    } else if (action == WAVE) {
      float hand = 11 + sin(t * PI / 200) * 4;
      drawLimb(0, 11, -6 * direction, 20);
      drawBentLimb(0, 11, 9, 9, hand, -2, direction);
    } else if (action == DANCE) {
      int side = t / 300 % 2 ? 1 : -1;  // um braço para cima, outro para baixo
      drawLimb(0, 11, 11 * side, 3);
      drawLimb(0, 11, -10 * side, 17);
    } else if (action == STRETCH) {
      float up = sin(t * PI / 1800);  // sobe devagar e desce
      drawLimb(0, 11, -6 - 5 * up, 20 - 26 * up);
      drawLimb(0, 11, 6 + 5 * up, 20 - 26 * up);
    } else if (action == JUMP) {
      drawLimb(0, 11, -11, 4);
      drawLimb(0, 11, 11, 4);
    } else if (action == SIT || action == SLEEP) {
      drawLimb(0, 11, -7 * direction, 20 + 5 * sitting());  // apoiado no chão
      drawLimb(0, 11, 8 * direction, 19);                   // no joelho
    } else {
      drawLimb(0, 11, -6, 20);
      drawLimb(0, 11, 6, 20);
    }
  }

  void drawBall() {
    float away = 9, height = 0;
    long flying = (long)timeInAction() - KICK_MS;
    if (flying > 0) {
      away += flying * 0.08;
      height = fabs(sin(flying * PI / 500)) * 14 * max(0.0f, 1 - flying / 1500.0f);  // quica cada vez menos
    }

    int x = headX + away * direction * size();
    int y = headY + (38 - height) * size();
    if (x >= 3 && x < 125) display.drawDisc(x, y, 2);
  }

  // Letras "z" que sobem enquanto ele dorme
  void drawSnore() {
    for (int i = 0; i < 2; i++) {
      int rise = (timeInAction() / 80 + i * 10) % 20;
      int x = headX + 9 + rise / 3;
      int y = headY - 8 - rise / 2;
      int width = 3 + rise / 7;
      if (y < 0) continue;
      display.drawHLine(x, y, width);
      display.drawLine(x + width - 1, y, x, y + width - 1);
      display.drawHLine(x, y + width - 1, width);
    }
  }

  // Braço ou perna com dobra no meio. side espelha: 1 = direita, -1 = esquerda
  void drawBentLimb(float x1, float y1, float x2, float y2, float x3, float y3, float side) {
    int mirror = side < 0 ? -1 : 1;
    drawLimb(x1 * mirror, y1, x2 * mirror, y2);
    drawLimb(x2 * mirror, y2, x3 * mirror, y3);
  }

  // Linha grossa que cresce com o zoom e ignora o que fica fora da tela
  void drawLimb(float x1, float y1, float x2, float y2) {
    float scale = zoom * 10;
    int thickness = max(1, (int)lround(2 * scale));
    int steps = max(1, (int)ceil(max(fabs(x2 - x1), fabs(y2 - y1)) * scale));

    for (int i = 0; i <= steps; i++) {
      float part = (float)i / steps;
      int x = headX + (x1 + (x2 - x1) * part) * scale - thickness / 2;
      int y = headY + (y1 + (y2 - y1) * part) * scale;
      if (x >= 0 && x < 128 && y >= 0 && y < 64) {
        display.drawBox(x, y, thickness, thickness);
      }
    }
  }
};
