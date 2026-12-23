#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "segredos.h"  // REDE e SENHA: copie de segredos.exemplo.h

const int LEDS[] = {16, 17, 18, 19, 21, 22, 23};
const int LEDS_SIZE = sizeof(LEDS) / sizeof(LEDS[0]);
const int INTERRUPTOR = 4;
const int ACTIVE_TIME_IN_MS = 100;

WebServer server(80);

void setup() {
  Serial.begin(115200);

  for(int led : LEDS) {
    pinMode(led, OUTPUT);
  }
  pinMode(INTERRUPTOR, INPUT_PULLUP);

  WiFi.begin(REDE, SENHA);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  if (MDNS.begin("testes")) {
    WiFi.setSleep(false);
    MDNS.addService("http", "tcp", 80);
    Serial.println("Acesse http://testes.local");

    Serial.println();
    Serial.println(WiFi.localIP());
  }
  
  server.on("/", render);
  server.on("/db", []() { doubleOn(); render(); });
  server.on("/fo", []() { fromOn(); render(); });
  server.on("/sl", []() { sequenceLed(); render(); });
  server.on("/il", []() { individualLed(); render(); });
  server.begin();
}

void render() {
  server.send(200, "text/html; charset=utf-8",
    "<meta name='viewport' content='width=device-width'>"
    "<h1>Double On | <a href='/db'>Ativar</a></h1>"
    "<h1>From On | <a href='/fo'>Ativar</a></h1>"
    "<h1>Sequence Led | <a href='/sl'>Ativar</a></h1>"
    "<h1>Individual Led | <a href='/il'>Ativar</a></h1>");
}

void loop() {
  server.handleClient();

  if(!isOn()) {
    return;
  }
  
  doubleOn();
  delay(1000);

  fromOn();
  delay(1000);

  sequenceLed();
  delay(1000);
  
  individualLed();
  delay(1000);
}

void doubleOn() {
  for(int i = 0; i < LEDS_SIZE - 2; i++) {
    digitalWrite(LEDS[i], HIGH);
    digitalWrite(LEDS[i+2], HIGH);
    delay(500);

    digitalWrite(LEDS[i], LOW);
    digitalWrite(LEDS[i+2], LOW);
  }

  for(int k = LEDS_SIZE - 2; k > 1; k--) {
    digitalWrite(LEDS[k], HIGH);
    digitalWrite(LEDS[k-2], HIGH);
    delay(500);

    digitalWrite(LEDS[k], LOW);
    digitalWrite(LEDS[k-2], LOW);
  }
}

void fromOn() {
  int const waitingInMs = 50;
  for(int i = 0; i < LEDS_SIZE; i++) {
    digitalWrite(LEDS[i], HIGH);
    delay(waitingInMs);

    for(int k = i; k < LEDS_SIZE; k++) {
      digitalWrite(LEDS[k], HIGH);
      delay(waitingInMs);
    }

    delay(waitingInMs);

    for(int k = LEDS_SIZE - 1; k >= i; k--) {
      digitalWrite(LEDS[k], LOW);
      delay(waitingInMs);
    }
  }

  for(int i = LEDS_SIZE - 1; i >= 0; i--) {
    digitalWrite(LEDS[i], HIGH);
    delay(waitingInMs);

    for(int k = i; k >= 0; k--) {
      digitalWrite(LEDS[k], HIGH);
      delay(waitingInMs);
    }

    delay(waitingInMs);

    for(int k = 0; k <= i; k++) {
      digitalWrite(LEDS[k], LOW);
      delay(waitingInMs);
    }
  }
}

void sequenceLed() {
  for(int i = 0; i < LEDS_SIZE; i++) {
    digitalWrite(LEDS[i], HIGH);
    delay(ACTIVE_TIME_IN_MS);
  }

  for(int i = LEDS_SIZE - 1; i >= 0; i--) {
    digitalWrite(LEDS[i], LOW);
    delay(ACTIVE_TIME_IN_MS);
  }
}

void individualLed() {
  for(int i = 0; i < LEDS_SIZE; i++) {
    digitalWrite(LEDS[i], HIGH);
    delay(ACTIVE_TIME_IN_MS);
    digitalWrite(LEDS[i], LOW);
  }

  for(int i = LEDS_SIZE - 1; i >= 0; i--) {
    digitalWrite(LEDS[i], HIGH);
    delay(ACTIVE_TIME_IN_MS);
    digitalWrite(LEDS[i], LOW);
  }
}

bool isOn() {
  return digitalRead(INTERRUPTOR) == LOW;
}