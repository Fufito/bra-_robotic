#include <Servo.h>

// ==== Pines ====
const uint8_t SERVO_PINS[4] = {4, 5, 6, 7};        // 4 servos
const uint8_t AXES_PINS[4]  = {A0, A1, A2, A3};    // VRX1, VRY1, VRX2, VRY2
const uint8_t SW1_PIN = 2;                         // botón joystick 1
const uint8_t SW2_PIN = 8;                         // botón joystick 2

// ==== Objetos servo ====
Servo servos[4];

// ==== Calibración y filtros ====
int center[4] = {512, 512, 512, 512};
const int DEADZONE = 30;     // zona muerta en torno al centro
const float ALPHA = 0.25;    // suavizado (0..1)
float filt[4] = {90, 90, 90, 90};

// Opcional: invertir canales si un servo va al revés
bool invert[4] = {false, false, false, false};

// Limitar ángulos para no forzar la mecánica
const int MIN_ANG[4] = {0, 0, 0, 0};
const int MAX_ANG[4] = {180, 180, 180, 180};

int analogToAngle(int raw, int c) {
  // Aplica zona muerta y reescala
  int v = raw;
  if (abs(v - c) <= DEADZONE) v = c;
  else if (v > c) v = map(v, c + DEADZONE, 1023, c, 1023);
  else            v = map(v, 0, c - DEADZONE, 0, c);

  int ang = map(v, 0, 1023, 0, 180);
  ang = constrain(ang, 0, 180);
  return ang;
}

void centerServos() {
  for (int i = 0; i < 4; i++) {
    filt[i] = 90;
    servos[i].write(90);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    servos[i].attach(SERVO_PINS[i]);
    servos[i].write(90);
  }

  pinMode(SW1_PIN, INPUT_PULLUP);
  pinMode(SW2_PIN, INPUT_PULLUP);

  // Auto-centrado: suelta las palancas al encender
  delay(300);
  long acc[4] = {0,0,0,0};
  for (int n = 0; n < 20; n++) {
    for (int a = 0; a < 4; a++) acc[a] += analogRead(AXES_PINS[a]);
    delay(5);
  }
  for (int a = 0; a < 4; a++) center[a] = acc[a] / 20;

  centerServos();
}

void loop() {
  int raw[4];
  for (int a = 0; a < 4; a++) raw[a] = analogRead(AXES_PINS[a]);

  for (int i = 0; i < 4; i++) {
    int target = analogToAngle(raw[i], center[i]);
    if (invert[i]) target = 180 - target;
    target = constrain(target, MIN_ANG[i], MAX_ANG[i]);
    // Suavizado exponencial
    filt[i] = ALPHA * target + (1.0 - ALPHA) * filt[i];
    servos[i].write((int)filt[i]);
  }

  // Pulsar SW1 para centrar todos los servos
  if (digitalRead(SW1_PIN) == LOW) centerServos();

  // Pulsar SW2 para recalibrar centros (deja palancas sueltas y pulsa)
  if (digitalRead(SW2_PIN) == LOW) {
    long acc[4] = {0,0,0,0};
    for (int n = 0; n < 20; n++) {
      for (int a = 0; a < 4; a++) acc[a] += analogRead(AXES_PINS[a]);
      delay(5);
    }
    for (int a = 0; a < 4; a++) center[a] = acc[a] / 20;
  }

  delay(10); // ~100 Hz
}
