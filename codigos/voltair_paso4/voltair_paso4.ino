// VOLTAIR - prueba de motores
#define IN1_IZQ 32
#define IN2_IZQ 33
#define PWM_IZQ 25
#define IN1_DER 14
#define IN2_DER 27
#define PWM_DER 26
#define STBY    13
#define VBAT_PIN 35

// Si un lado gira al reves, cambiad su false por true
bool INVERTIR_IZQ = true;
bool INVERTIR_DER = false;

const int VEL = 120;   // velocidad de prueba (0-255), baja a proposito

float leerBateria() {
  uint32_t s = 0;
  for (int i = 0; i < 20; i++) { s += analogReadMilliVolts(VBAT_PIN); delay(2); }
  return (s / 20.0) / 1000.0 * 3.2;
}

void motorIzq(int v) {                 // v de -255 (atras) a 255 (adelante)
  if (INVERTIR_IZQ) v = -v;
  digitalWrite(IN1_IZQ, v > 0);
  digitalWrite(IN2_IZQ, v < 0);
  analogWrite(PWM_IZQ, abs(v));
}

void motorDer(int v) {
  if (INVERTIR_DER) v = -v;
  digitalWrite(IN1_DER, v > 0);
  digitalWrite(IN2_DER, v < 0);
  analogWrite(PWM_DER, abs(v));
}

void parar() { motorIzq(0); motorDer(0); }

void paso(const char* texto, int izq, int der, int ms) {
  Serial.println(texto);
  motorIzq(izq);
  motorDer(der);
  delay(ms);
  parar();
  delay(1500);
}

void setup() {
  pinMode(IN1_IZQ, OUTPUT); pinMode(IN2_IZQ, OUTPUT); pinMode(PWM_IZQ, OUTPUT);
  pinMode(IN1_DER, OUTPUT); pinMode(IN2_DER, OUTPUT); pinMode(PWM_DER, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);
  parar();
  Serial.begin(115200);
  delay(500);
  Serial.println("VOLTAIR - Paso 4: motores");
}

void loop() {
  float v = leerBateria();
  if (v < 6.6) {                        // bateria apagada o descargada
    digitalWrite(STBY, LOW);
    Serial.print("Bateria: "); Serial.print(v, 2);
    Serial.println(" V -> motores BLOQUEADOS (enciende el interruptor)");
    delay(1000);
    return;
  }

  digitalWrite(STBY, HIGH);             // activar drivers
  Serial.println("------ Bateria OK, empieza la prueba ------");
  delay(2000);
  paso("1) IZQUIERDA adelante", VEL, 0, 2000);
  paso("2) IZQUIERDA atras",   -VEL, 0, 2000);
  paso("3) DERECHA adelante",   0, VEL, 2000);
  paso("4) DERECHA atras",      0, -VEL, 2000);
  paso("5) LAS DOS adelante",   VEL, VEL, 2000);
  digitalWrite(STBY, LOW);
  Serial.println("------ Fin. Se repite en 5 segundos ------");
  delay(5000);
}