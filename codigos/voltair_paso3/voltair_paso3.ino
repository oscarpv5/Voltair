// VOLTAIR - lectura de la bateria
#define STBY      13   // drivers de motores (APAGADOS)
#define VBAT_PIN  35   // VBAT_SENSE: divisor R4 22k / R5 10k

const float DIVISOR = (22.0 + 10.0) / 10.0;   // = 3.2
float CALIBRACION = 1.00;   // se ajusta despues comparando con el multimetro

float leerBateria() {
  uint32_t suma = 0;
  for (int i = 0; i < 20; i++) {              // 20 lecturas para quitar ruido
    suma += analogReadMilliVolts(VBAT_PIN);
    delay(2);
  }
  float mV = suma / 20.0;
  return (mV / 1000.0) * DIVISOR * CALIBRACION;
}

void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);                    // motores desactivados
  Serial.begin(115200);
  delay(500);
  Serial.println("VOLTAIR - Paso 3: bateria");
}

void loop() {
  float v = leerBateria();
  Serial.print("Bateria: ");
  Serial.print(v, 2);
  Serial.print(" V   (");
  Serial.print(v / 2.0, 2);
  Serial.print(" V por celda)");
  if (v > 1.0 && v < 6.6) Serial.print("   <-- CARGAR BATERIA");
  Serial.println();
  delay(1000);
}