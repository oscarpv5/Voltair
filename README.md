# VOLTAIR – Robot minisumo autónomo

<img src="logo.png" alt="Logo VOLTAIR" width="200">

Robot de minisumo autónomo diseñado y construido para la categoría **Mini** de la normativa de lucha de sumo de [OSHWDem](https://rules.oshwdem.org/loita_sumo_es), dentro de la asignatura de **Electrotecnia** (2º curso).

## Equipo

| Integrante |
| --- |
| Antón Freijo Rabanal |
| Óscar Pillado Villaverde |

## Contenido del repositorio

| Carpeta / archivo | Qué contiene |
| --- | --- |
| `PlacaPCB-Voltair/` | Proyecto de KiCad: esquemático, PCB y librería de huellas propia (`voltair.pretty`) |
| `codigos/` | Programas para el ESP32: versión de torneo, versión de pruebas y programas de prueba por pasos |
| `chasis_tapa_PLA.gcode.3mf` | Chasis y tapa listos para imprimir en PLA (Bambu Lab P1S) |
| `Informe del proyecto VOLTAIR – Robot minisumo.pdf` | Informe del proyecto: electrónica, mecánica, software, costes y fotos |
| `Voltair.jpeg` | Boceto principal del robot |

## Hardware

| Bloque | Componente |
| --- | --- |
| Control | ESP32 DevKit (30 pines) |
| Motores | 4 × N20 6 V 500 rpm, ruedas de goma Ø 32 mm |
| Drivers | 2 × TB6612FNG (uno por lado) |
| Detección del rival | VL53L0X (ToF, I2C): izquierdo y derecho operativos, central opcional |
| Detección de línea | 2 × QRE1113 (analógicos) |
| Arranque | Receptor IR TSOP38238 (mando RC5 del árbitro) |
| Alimentación | LiPo 2S 450 mAh + interruptor + regulador MP1584EN a 5 V |
| Estructura | Chasis y tapa de diseño propio impresos en PLA, PCB propia de 70 × 60 mm |

## Pines del ESP32

| Señal | GPIO |
| --- | --- |
| Motores izquierdos (IN1 / IN2 / PWM) | 32 / 33 / 25 |
| Motores derechos (IN1 / IN2 / PWM) | 14 / 27 / 26 |
| STBY drivers | 13 |
| Línea izquierda (J9) | 34 (puente desde GPIO22) |
| Línea derecha (J10) | 4 |
| I2C SDA / SCL | 18 / 19 |
| XSHUT ToF izquierdo / central / derecho | 23 / 17 / 15 |
| Receptor IR (START) | 39 |
| Medida de batería (divisor 22 k / 10 k) | 35 |

## Cómo cargar el programa

1. Instalar **Arduino IDE 2** y el paquete de placas **esp32** de Espressif.
2. Instalar las librerías **VL53L0X** (Pololu) e **IRremote**.
3. Elegir la placa **ESP32 Dev Module** y el puerto COM correspondiente.
4. Abrir el programa de la carpeta `codigos/` y pulsar **Subir**.

Cada `.ino` debe estar dentro de una carpeta con su mismo nombre para que Arduino IDE lo abra.

## Uso en combate

1. Encender el interruptor y dejar el robot **1–2 segundos quieto sobre el negro**: se calibra solo para detectar la línea blanca.
2. Elegir hacia qué lado empieza a girar: **tapar el sensor de distancia izquierdo** 1 segundo → izquierda (LED rápido); **tapar el derecho** → derecha (LED lento).
3. Apartar la mano y esperar a que el árbitro pulse el **mando RC5**: el robot arranca al instante.

## Comportamiento del robot

- **Busca** girando sobre sí mismo hasta encontrar al rival.
- **Ataca** recto si lo ven los dos sensores, o en curva si lo ve uno.
- Si lo **pierde**, frena y gira hacia el lado por donde se fue.
- Si detecta la **línea blanca**, retrocede, da media vuelta y vuelve hacia el centro.

## Licencia

Proyecto de hardware y software libre bajo licencia **CC BY-SA 4.0**.
