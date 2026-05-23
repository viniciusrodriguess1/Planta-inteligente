#include <ESP32Servo.h>

const int ldrEsqPin = 34;
const int ldrDirPin = 35;
const int potPin = 25;

const int servoHorPin = 27;
const int servoVerPin = 26;

Servo servoHor;
Servo servoVer;

int anguloHor = 90;
int anguloVer = 0;

unsigned long lastMove = 0;

// ===== FILTRO =====
#define NUM_AMOSTRAS 5

int leiturasEsq[NUM_AMOSTRAS];
int leiturasDir[NUM_AMOSTRAS];

int somaEsq = 0;
int somaDir = 0;
int indice = 0;

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);

  servoHor.setPeriodHertz(50);
  servoHor.attach(servoHorPin, 500, 2400);

  servoVer.setPeriodHertz(50);
  servoVer.attach(servoVerPin, 500, 2400);

  servoHor.write(anguloHor);
  servoVer.write(anguloVer);
}

void loop() {

  // ===== FILTRO MAIS RÁPIDO =====
  somaEsq -= leiturasEsq[indice];
  somaDir -= leiturasDir[indice];

  leiturasEsq[indice] = analogRead(ldrEsqPin);
  leiturasDir[indice] = analogRead(ldrDirPin);

  somaEsq += leiturasEsq[indice];
  somaDir += leiturasDir[indice];

  indice = (indice + 1) % NUM_AMOSTRAS;

  int leituraEsq = somaEsq / NUM_AMOSTRAS;
  int leituraDir = somaDir / NUM_AMOSTRAS;

  int leituraPot = analogRead(potPin);

  // 👉 velocidade controlada pelo potenciômetro
  int intervalo = map(leituraPot, 0, 4095, 5, 100);

  int diferenca = leituraEsq - leituraDir;

  int sensibilidade = 40;

  if (millis() - lastMove > intervalo) {

    // ===== HORIZONTAL (SUAVE E LIMITADO) =====
    if (diferenca > sensibilidade && anguloHor < 180) {
      anguloHor++;
    } 
    else if (diferenca < -sensibilidade && anguloHor > 0) {
      anguloHor--;
    }

    servoHor.write(anguloHor);

    // ===== VERTICAL (SOBE COM LUZ, DESCE SEM) =====
    int luzMedia = (leituraEsq + leituraDir) / 2;

    int limiteLuz = 1500; // ajuste isso

    if (luzMedia > limiteLuz && anguloVer < 180) {
      anguloVer++;  // cresce
    } 
    else if (luzMedia < limiteLuz && anguloVer > 0) {
      anguloVer--;  // "encolhe"
    }

    servoVer.write(anguloVer);

    lastMove = millis();
  }

  // DEBUG
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 200) {
    Serial.print("Esq: "); Serial.print(leituraEsq);
    Serial.print(" | Dir: "); Serial.print(leituraDir);
    Serial.print(" | Luz: "); Serial.print((leituraEsq + leituraDir)/2);
    Serial.print(" | Hor: "); Serial.print(anguloHor);
    Serial.print(" | Ver: "); Serial.println(anguloVer);
    lastPrint = millis();
  }
}