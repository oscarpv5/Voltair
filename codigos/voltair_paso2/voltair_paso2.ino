// VOLTAIR - prueba del ESP32
#define LED   2    // LED azul del propio ESP32
#define STBY 13    // activa los drivers de motores (aqui lo dejamos APAGADO)

void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);     // motores desactivados por seguridad
  pinMode(LED, OUTPUT);
  Serial.begin(115200);
  delay(500);
  Serial.println("VOLTAIR: ESP32 funcionando");
}

void loop() {
  digitalWrite(LED, HIGH);
  delay(500);
  digitalWrite(LED, LOW);
  delay(500);
  Serial.println("Hola desde VOLTAIR");
}