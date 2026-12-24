const int TRIGGER = 27;
const int ECHO = 34;

float readDistance() {
  digitalWrite(TRIGGER, LOW);
  delayMicroseconds(2);
  
  digitalWrite(TRIGGER, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIGGER, LOW);

  long tempo = pulseIn(ECHO, HIGH, 25000); //é devolvido em µs (microsegundo)
  if (tempo == 0) return 999;      // não houve eco

  return tempo * 0.0343 / 2;       //velocidade do som na mesma grandeza do intervalo do eco (centímetro por microsegundo). Divido por 2 porque é ida e volta.
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIGGER, OUTPUT);
  pinMode(ECHO, INPUT);
}

void loop() {
  Serial.printf("%.0f cm\n", readDistance());
  delay(200);
}