// VOLTAIR - Paso 6 v3: sensores de distancia VL53L0X
#include <Wire.h>
#include <VL53L0X.h>

#define STBY    13
#define SDA_PIN 18
#define SCL_PIN 19

const int XSHUT[3] = {23, 17, 15};          // J6 IZQ, J7 CEN, J8 DER
const char* NOMBRE[3] = {"IZQ", "CEN", "DER"};
VL53L0X tof[3];
bool ok[3] = {false, false, false};

// pregunta si hay alguien en esa direccion, sin leer nada
bool hayAlguien(byte dir) {
  Wire.beginTransmission(dir);
  Wire.write(0xC0);
  return Wire.endTransmission() == 0;
}

void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);                  // motores apagados
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("VOLTAIR - Paso 6 v3");

  for (int i = 0; i < 3; i++) {             // apagar los 3
    pinMode(XSHUT[i], OUTPUT);
    digitalWrite(XSHUT[i], LOW);
  }
  delay(50);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  for (int i = 0; i < 3; i++) {             // encender de uno en uno
    digitalWrite(XSHUT[i], HIGH);
    delay(50);
    if (!hayAlguien(0x29)) {
      Serial.printf("Sensor %s: no conectado\n", NOMBRE[i]);
      digitalWrite(XSHUT[i], LOW);          // lo dejamos apagado
      continue;
    }
    tof[i].setTimeout(200);
    ok[i] = tof[i].init();
    if (ok[i]) {
      tof[i].setAddress(0x30 + i);
      tof[i].startContinuous();
    }
    Serial.printf("Sensor %s: %s\n", NOMBRE[i], ok[i] ? "OK" : "FALLO al arrancar");
  }
}

void loop() {
  for (int i = 0; i < 3; i++) {
    Serial.printf("%s: ", NOMBRE[i]);
    if (!ok[i]) {
      Serial.print("---       ");
    } else {
      int d = tof[i].readRangeContinuousMillimeters();
      if (tof[i].timeoutOccurred()) Serial.print("timeout   ");
      else if (d >= 8000)           Serial.print("lejos     ");
      else                          Serial.printf("%4d mm   ", d);
    }
  }
  Serial.println();
  delay(200);
}