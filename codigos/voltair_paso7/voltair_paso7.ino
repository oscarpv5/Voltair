// VOLTAIR - receptor IR del modulo de inicio
#include <IRremote.hpp>

#define STBY    13
#define IR_PIN  39     // IR_START (salida OUT del TSOP38238)

void setup() {
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);                    // motores apagados
  Serial.begin(115200);
  delay(500);
  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("VOLTAIR - Paso 7: apunta con un mando al receptor");
}

void loop() {
  if (IrReceiver.decode()) {
    IrReceiver.printIRResultShort(&Serial);   // muestra protocolo, direccion y comando
    if (IrReceiver.decodedIRData.protocol == RC5) {
      Serial.print("   >>> RC5  direccion: ");
      Serial.print(IrReceiver.decodedIRData.address);
      Serial.print("   comando: ");
      Serial.println(IrReceiver.decodedIRData.command);
    }
    IrReceiver.resume();                      // preparado para el siguiente
  }
}