// VOLTAIR - Programa de combate v22 TORNEO
// Mando del arbitro RC5 (unico mando que acepta):
//   - Modulo de arranque estandar: PROGRAMAR (dir 0x0B), START/STOP (dir 0x07)
//   - Mando RC5 sencillo (otra direccion): una pulsacion arranca, otra para
//   - Cada codigo RC5 recibido se muestra en el monitor
// - Linea: umbral con tope (max 100) y 3 lecturas seguidas -> sin falsas alarmas
// - Al tocar la linea: atras corto -> MEDIA VUELTA -> al centro
// - Rival solo si se ve en 2 medidas seguidas (ignora fantasmas)
// - Elegir lado de giro inicial tapando un sensor 1 s en PARADO
#include <Wire.h>
#include <VL53L0X.h>
#include <IRremote.hpp>

// ===== PINES =====
#define IN1_IZQ   32
#define IN2_IZQ   33
#define PWM_IZQ   25
#define IN1_DER   14
#define IN2_DER   27
#define PWM_DER   26
#define STBY      13
#define LINEA_IZQ 34
#define LINEA_DER 4
#define SDA_PIN   18
#define SCL_PIN   19
#define IR_PIN    39
#define VBAT      35
#define LED       2

// ===== AJUSTES (aqui se cambia todo) =====
const bool  INVERTIR_IZQ = true;
const bool  INVERTIR_DER = false;
const float PORCENTAJE_UMBRAL = 0.30;  // umbral linea = 30% del negro...
const int   UMBRAL_MINIMO     = 30;    // ...pero nunca menos de esto
const int   UMBRAL_MAXIMO     = 100;   // ...ni mas de esto (blanco real = 0-20)
const int   LECTURAS_BLANCO   = 3;     // lecturas seguidas para creerse el blanco
const int   DIST_RIVAL        = 500;   // mm: empieza a perseguir si esta mas cerca
const int   DIST_SOLTAR       = 600;   // mm: deja de perseguir si se aleja mas
const int   DIST_CERCA        = 250;   // mm: tras el borde, solo ataca si esta asi de cerca
const int   DIST_TAPAR        = 50;    // mm: mano tapando un sensor para elegir lado
const int   MEDIDAS_SEGUIDAS  = 2;     // medidas seguidas para creerse que hay rival

// velocidades (0-255)
const int   V_GIRAR      = 80;   // girar buscando (si zumba sin moverse, subidlo)
const int   V_ATAQUE     = 160;  // recto a por el
const int   V_CURVA_RAP  = 150;  // rueda de fuera en la curva hacia el rival
const int   V_CURVA_LEN  = 0;    // rueda de dentro en la curva hacia el rival
const int   V_HUIR       = 120;  // marcha atras y media vuelta en el borde
const int   V_CENTRO     = 160;  // avanzar hacia el centro

// tiempos (ms)
const unsigned long T_ATRAS         = 150;   // marcha atras al ver blanco
const unsigned long T_MEDIA_VUELTA  = 500;   // giro de 180 grados
const unsigned long T_AL_CENTRO     = 470;   // avanzar recto hacia el centro
const unsigned long T_FRENO         = 50;    // frenazo al perder al rival
const unsigned long T_FRENO_VER     = 40;    // frenazo al encontrarlo girando
const unsigned long T_PERDIDO       = 150;   // sin verlo este tiempo = perdido
const unsigned long T_TAPAR         = 1000;  // tiempo tapando un sensor para elegir lado

// ===== MANDO DEL ARBITRO (RC5) =====
const uint16_t RC5_DIR_PROGRAMAR   = 0x0B;  // modulo de arranque: orden "programar"
const uint16_t RC5_DIR_START_STOP  = 0x07;  // modulo de arranque: ordenes start/stop
const bool     PERMITIR_RC5_SIMPLE = true;  // mando RC5 de otra direccion: pulsar = arrancar/parar

// ===== SENSORES DISTANCIA =====
const int XSHUT[3] = {23, 17, 15};   // J6 IZQ, J7 CEN, J8 DER
const char* NOMBRE[3] = {"IZQ", "CEN", "DER"};
VL53L0X tof[3];
bool ok[3] = {false, false, false};
int dist[3] = {-1, -1, -1};
unsigned long ultimaMedida[3] = {0, 0, 0};
bool viendo[3] = {false, false, false};
int seguidas[3] = {0, 0, 0};
unsigned long ultimoVisto[3] = {0, 0, 0};

// ===== CALIBRADO LINEA =====
float negroI = 0, negroD = 0;
int umbralI = 100, umbralD = 100;
int cuentaBlancoI = 0, cuentaBlancoD = 0;

// ===== ESTADO =====
bool luchando = false;
int fase = 0;                 // 0 normal, 1 marcha atras, 2 media vuelta, 3 al centro
unsigned long finFase = 0;
unsigned long inicioGiro = 0;
unsigned long frenarHasta = 0;
unsigned long frenarVerHasta = 0;
bool persiguiendo = false;
bool buscando = false;
int sentidoBorde = 1;
int ladoInicial = 1;          // elegido tapando un sensor: +1 der, -1 izq
int ladoPerdido = 1;          // +1 = derecha, -1 = izquierda
unsigned long tapaI = 0, tapaD = 0;
bool idProgramado = false;    // modulo de arranque: numero de ring recibido
uint16_t dohyoID = 0;
unsigned long ultimoIR = 0;
unsigned long ultimoPrint = 0;
unsigned long ultimoNegro = 0;
const char* accion = "";

// ===== MOTORES =====
void motorIzq(int v) {
  if (INVERTIR_IZQ) v = -v;
  v = constrain(v, -255, 255);
  digitalWrite(IN1_IZQ, v > 0);
  digitalWrite(IN2_IZQ, v < 0);
  analogWrite(PWM_IZQ, abs(v));
}
void motorDer(int v) {
  if (INVERTIR_DER) v = -v;
  v = constrain(v, -255, 255);
  digitalWrite(IN1_DER, v > 0);
  digitalWrite(IN2_DER, v < 0);
  analogWrite(PWM_DER, abs(v));
}
void motores(int iz, int de) { motorIzq(iz); motorDer(de); }
void girar(int lado, int v) { motores(lado * v, -lado * v); }   // +1 derecha, -1 izquierda

// freno en seco del TB6612: IN1 = IN2 = HIGH
void frenar() {
  digitalWrite(IN1_IZQ, HIGH); digitalWrite(IN2_IZQ, HIGH); analogWrite(PWM_IZQ, 255);
  digitalWrite(IN1_DER, HIGH); digitalWrite(IN2_DER, HIGH); analogWrite(PWM_DER, 255);
}

// ===== DISTANCIA (sin esperar) =====
bool hayAlguien(byte dir) {
  Wire.beginTransmission(dir);
  Wire.write(0xC0);
  return Wire.endTransmission() == 0;
}
void leerDistancias() {
  unsigned long ahora = millis();
  for (int i = 0; i < 3; i++) {
    if (!ok[i]) { dist[i] = -1; continue; }
    if ((tof[i].readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) != 0) {
      uint16_t d = tof[i].readReg16Bit(VL53L0X::RESULT_RANGE_STATUS + 10);
      tof[i].writeReg(VL53L0X::SYSTEM_INTERRUPT_CLEAR, 0x01);
      dist[i] = (d >= 8000 || d == 0) ? 9999 : d;
      ultimaMedida[i] = ahora;

      if (dist[i] < DIST_RIVAL) seguidas[i]++; else seguidas[i] = 0;

      if (viendo[i]) viendo[i] = dist[i] < DIST_SOLTAR;
      else           viendo[i] = seguidas[i] >= MEDIDAS_SEGUIDAS;
      if (viendo[i]) ultimoVisto[i] = ahora;
    } else if (ahora - ultimaMedida[i] > 200) {
      dist[i] = 9999;
      seguidas[i] = 0;
      viendo[i] = false;
    }
  }
}
bool ve(int i, unsigned long ahora) {
  return ultimoVisto[i] != 0 && (ahora - ultimoVisto[i] < T_PERDIDO);
}
bool veCerca(int i, unsigned long ahora) {
  return ve(i, ahora) && dist[i] > 0 && dist[i] < DIST_CERCA;
}
void olvidarRival() {
  for (int i = 0; i < 3; i++) { ultimoVisto[i] = 0; viendo[i] = false; seguidas[i] = 0; }
}

void calcularUmbrales() {
  umbralI = constrain((int)(negroI * PORCENTAJE_UMBRAL), UMBRAL_MINIMO, UMBRAL_MAXIMO);
  umbralD = constrain((int)(negroD * PORCENTAJE_UMBRAL), UMBRAL_MINIMO, UMBRAL_MAXIMO);
}

// ===== ARRANCAR / PARAR =====
void empezarCombate() {
  if (luchando) return;
  luchando = true;
  fase = 0;
  ladoPerdido = ladoInicial;
  frenarHasta = 0;
  frenarVerHasta = 0;
  persiguiendo = false;
  buscando = false;
  cuentaBlancoI = 0;
  cuentaBlancoD = 0;
  calcularUmbrales();
  digitalWrite(STBY, HIGH);
  Serial.printf(">>> COMBATE <<<  lado inicial %s | negro I=%d D=%d -> umbral I=%d D=%d\n",
                ladoInicial < 0 ? "IZQ" : "DER", (int)negroI, (int)negroD, umbralI, umbralD);
}

void pararCombate() {
  if (!luchando) return;
  luchando = false;
  fase = 0;
  motores(0, 0);
  digitalWrite(STBY, LOW);
  Serial.println("=== PARADO ===");
}

// ===== MANDO DEL ARBITRO =====
void revisarMando() {
  if (!IrReceiver.decode()) return;
  decode_type_t protocolo = IrReceiver.decodedIRData.protocol;
  uint16_t dir = IrReceiver.decodedIRData.address;
  uint16_t cmd = IrReceiver.decodedIRData.command;
  bool repe = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
  IrReceiver.resume();

  // --- cualquier cosa que no sea RC5: se ignora ---
  if (protocolo != RC5) {
    if (protocolo != UNKNOWN)
      Serial.printf("Ignorado: %s dir 0x%X cmd 0x%X\n", getProtocolString(protocolo), dir, cmd);
    return;
  }

  // --- RC5: se muestra siempre (para saber que envia el mando del arbitro) ---
  Serial.printf("RC5 recibido: dir 0x%X cmd 0x%X%s\n", dir, cmd, repe ? " (repeticion)" : "");

  // 1) Modulo de arranque: PROGRAMAR -> guarda el numero de ring, NO arranca
  if (dir == RC5_DIR_PROGRAMAR) {
    dohyoID = cmd & 0xFE;
    idProgramado = true;
    Serial.printf("Programado: ring numero 0x%X (start = 0x%X, stop = 0x%X)\n",
                  dohyoID, dohyoID + 1, dohyoID);
    for (int i = 0; i < 6; i++) { digitalWrite(LED, i % 2); delay(60); }  // aviso con el LED
    return;
  }

  // 2) Modulo de arranque: START (impar) / STOP (par)
  if (dir == RC5_DIR_START_STOP) {
    uint16_t id = idProgramado ? dohyoID : (cmd & 0xFE);
    if (cmd == id + 1)  empezarCombate();
    else if (cmd == id) pararCombate();
    else Serial.println("Ignorado: start/stop de otro ring");
    return;
  }

  // 3) Mando RC5 sencillo (otra direccion): una pulsacion arranca, otra para
  if (PERMITIR_RC5_SIMPLE) {
    if (repe || millis() - ultimoIR < 1000) return;
    ultimoIR = millis();
    if (luchando) pararCombate(); else empezarCombate();
  }
}

// ===== SETUP =====
void setup() {
  pinMode(STBY, OUTPUT); digitalWrite(STBY, LOW);
  pinMode(IN1_IZQ, OUTPUT); pinMode(IN2_IZQ, OUTPUT);
  pinMode(IN1_DER, OUTPUT); pinMode(IN2_DER, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(22, INPUT);
  motores(0, 0);

  Serial.begin(115200);
  delay(500);
  Serial.println("\nVOLTAIR - combate v22 TORNEO");

  for (int i = 0; i < 3; i++) { pinMode(XSHUT[i], OUTPUT); digitalWrite(XSHUT[i], LOW); }
  delay(50);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  for (int i = 0; i < 3; i++) {
    digitalWrite(XSHUT[i], HIGH);
    delay(50);
    if (!hayAlguien(0x29)) {
      digitalWrite(XSHUT[i], LOW);
      Serial.printf("Sensor %s: no conectado\n", NOMBRE[i]);
      continue;
    }
    tof[i].setTimeout(200);
    ok[i] = tof[i].init();
    if (ok[i]) {
      tof[i].setAddress(0x30 + i);
      // modo largo alcance: ve mejor objetos oscuros (robots negros)
      tof[i].setSignalRateLimit(0.1);
      tof[i].setVcselPulsePeriod(VL53L0X::VcselPeriodPreRange, 18);
      tof[i].setVcselPulsePeriod(VL53L0X::VcselPeriodFinalRange, 14);
      tof[i].startContinuous();
    }    Serial.printf("Sensor %s: %s\n", NOMBRE[i], ok[i] ? "OK" : "FALLO");
  }

  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("Listo. Esperando mando del arbitro (RC5).");
}

// ===== LOOP =====
void loop() {
  revisarMando();
  leerDistancias();
  int li = analogRead(LINEA_IZQ);
  int ld = analogRead(LINEA_DER);
  unsigned long ahora = millis();

  // --- parado: medir el negro, elegir lado y mostrar datos ---
  if (!luchando) {
    if (ahora - ultimoNegro >= 30) {
      ultimoNegro = ahora;
      negroI = (negroI == 0) ? li : negroI * 0.9 + li * 0.1;
      negroD = (negroD == 0) ? ld : negroD * 0.9 + ld * 0.1;
      calcularUmbrales();
    }

    bool tapadoI = dist[0] > 0 && dist[0] < DIST_TAPAR;
    bool tapadoD = dist[2] > 0 && dist[2] < DIST_TAPAR;
    if (tapadoI && !tapadoD) {
      if (tapaI == 0) tapaI = ahora;
      if (ahora - tapaI > T_TAPAR && ladoInicial != -1) { ladoInicial = -1; Serial.println("Lado inicial: IZQUIERDA"); }
    } else tapaI = 0;
    if (tapadoD && !tapadoI) {
      if (tapaD == 0) tapaD = ahora;
      if (ahora - tapaD > T_TAPAR && ladoInicial != 1) { ladoInicial = 1; Serial.println("Lado inicial: DERECHA"); }
    } else tapaD = 0;

    digitalWrite(LED, (ahora / (ladoInicial < 0 ? 100 : 400)) % 2);   // rapido = izq, lento = der

    if (ahora - ultimoPrint > 300) {
      ultimoPrint = ahora;
      Serial.printf("PARADO [%s] | linea I=%4d (umbral %4d)  D=%4d (umbral %4d) | dist I=%4d D=%4d | ve I=%d D=%d | bat %.2f V\n",
                    ladoInicial < 0 ? "IZQ" : "DER", li, umbralI, ld, umbralD, dist[0], dist[2],
                    ve(0, ahora), ve(2, ahora), analogReadMilliVolts(VBAT) * 3.2 / 1000.0);
    }
    return;
  }

  // --- linea: blanco solo si se ve LECTURAS_BLANCO veces seguidas ---
  cuentaBlancoI = (li < umbralI) ? cuentaBlancoI + 1 : 0;
  cuentaBlancoD = (ld < umbralD) ? cuentaBlancoD + 1 : 0;
  bool blancoI = cuentaBlancoI >= LECTURAS_BLANCO;
  bool blancoD = cuentaBlancoD >= LECTURAS_BLANCO;

  bool vI = ve(0, ahora), vC = ve(1, ahora), vD = ve(2, ahora);
  bool veAlgo = vI || vC || vD;
  bool rivalCerca = veCerca(0, ahora) || veCerca(1, ahora) || veCerca(2, ahora);

  if (vI && !vD) ladoPerdido = -1;
  if (vD && !vI) ladoPerdido = 1;

  if (fase == 3 && rivalCerca) fase = 0;

  // --- 1) LINEA BLANCA (lo primero) ---
  if ((fase == 0 || fase == 3) && (blancoI || blancoD)) {
    fase = 1;
    finFase = ahora + T_ATRAS;
    sentidoBorde = blancoI ? 1 : -1;
    frenarHasta = 0;
    frenarVerHasta = 0;
    persiguiendo = false;
    buscando = false;
    olvidarRival();
  }

  if (fase == 1) {                                   // marcha atras corta
    motores(-V_HUIR, -V_HUIR);
    if (ahora >= finFase) {
      fase = 2;
      inicioGiro = ahora;
      finFase = ahora + T_MEDIA_VUELTA;
    }
    accion = "BORDE atras";
  } else if (fase == 2) {                            // media vuelta
    if (rivalCerca && ahora - inicioGiro >= T_MEDIA_VUELTA / 2) {
      fase = 0;
      accion = "VUELTA->RIVAL";
    } else {
      girar(sentidoBorde, V_HUIR);
      if (ahora >= finFase) {
        fase = 3;
        finFase = ahora + T_AL_CENTRO;
        ladoPerdido = sentidoBorde;
      }
      accion = "MEDIA VUELTA";
    }
  } else if (fase == 3) {                            // hacia el centro
    motores(V_CENTRO, V_CENTRO);
    if (ahora >= finFase) fase = 0;
    accion = "AL CENTRO";
  }
  // --- 2) RIVAL ---
  else if (veAlgo) {
    if (buscando) {
      buscando = false;
      frenarVerHasta = ahora + T_FRENO_VER;
    }
    if (ahora < frenarVerHasta) {
      frenar();
      accion = "FIJA";
    } else if (vC || (vI && vD)) {
      motores(V_ATAQUE, V_ATAQUE);
      accion = "ATACA recto";
    } else if (vI) {
      motores(V_CURVA_LEN, V_CURVA_RAP);
      accion = "CURVA izq";
    } else {
      motores(V_CURVA_RAP, V_CURVA_LEN);
      accion = "CURVA der";
    }
    persiguiendo = true;
  }
  // --- 3) LO HA PERDIDO: frenazo y a buscar ---
  else {
    if (persiguiendo) {
      persiguiendo = false;
      frenarHasta = ahora + T_FRENO;
    }
    if (ahora < frenarHasta) {
      frenar();
      accion = "FRENA";
    } else {
      girar(ladoPerdido, V_GIRAR);
      buscando = true;
      accion = (ladoPerdido < 0) ? "BUSCA izq" : "BUSCA der";
    }
  }

  // --- chivato LED ---
  if (fase == 1 || fase == 2)                     digitalWrite(LED, (ahora / 60) % 2);
  else if (accion[0] == 'A' || accion[0] == 'C')  digitalWrite(LED, HIGH);
  else                                            digitalWrite(LED, LOW);

  // --- chivato Serial ---
  if (ahora - ultimoPrint > 200) {
    ultimoPrint = ahora;
    Serial.printf("%-13s | linea I=%4d/%d D=%4d/%d | dist I=%4d D=%4d\n",
                  accion, li, umbralI, ld, umbralD, dist[0], dist[2]);
  }
}