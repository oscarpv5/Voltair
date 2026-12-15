// VOLTAIR - Paso 5c: sensores de linea (J9 puenteado a D34)
//   sensor de J9  -> cable soldado a GPIO 34 (analogico)
//   sensor de J10 -> GPIO 4 (analogico)
#define STBY        13
#define LINEA_J9    34
#define LINEA_J10    4
#define PIN_J9_PCB  22   // pista original de J9: entrada sin usar, no interfiere

void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);          // motores apagados
  pinMode(PIN_J9_PCB, INPUT);
  pinMode(LINEA_J9, INPUT);
  pinMode(LINEA_J10, INPUT);
  Serial.begin(115200);
  delay(500);
  Serial.println("VOLTAIR - Paso 5c: sensores de linea");
}

void loop() {
  Serial.print("J9: ");
  Serial.print(analogRead(LINEA_J9));
  Serial.print("     J10: ");
  Serial.println(analogRead(LINEA_J10));
  delay(300);
}