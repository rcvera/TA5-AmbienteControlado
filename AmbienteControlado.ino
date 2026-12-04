#include <Adafruit_Sensor.h>
#include "thingProperties.h"
#include <DHT.h>
#include <ESP32Servo.h>

// ---------- Pines ----------
#define PIN_DHT   4
#define PIN_LDR   34    // ADC1: el ADC2 no funciona con WiFi activo
#define PIN_SERVO 25
#define PIN_LED   2     // alarma local de luz excesiva

// ---------- Ajustes ----------
#define TIPO_DHT DHT11
const float HISTERESIS = 1.0;                   // °C
const int   LUZ_ALARMA = 80;                    // % de luz que enciende el LED rojo
const int   ANGULO_ON  = 90;                    // compuerta abierta (ventilador encendido)
const int   ANGULO_OFF = 0;                     // compuerta cerrada (ventilador apagado)
const unsigned long INTERVALO_LECTURA = 2000;   // ms (el DHT11 necesita mínimo 2 s)

DHT dht(PIN_DHT, TIPO_DHT);
Servo servo;
unsigned long ultimaLectura = 0;
bool horarioAnterior = false;   // para detectar el fin de la ventana del horario

void setup() {
  Serial.begin(115200);
  delay(1500);   // solo en setup; el loop() no usa delay()

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  dht.begin();
  servo.setPeriodHertz(50);
  servo.attach(PIN_SERVO, 500, 2400);
  servo.write(ANGULO_OFF);

  initProperties();
  umbral = 28.0;   // valor por defecto; si ya hay uno guardado en la nube, lo reemplaza al conectar

  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
}

void loop() {
  ArduinoCloud.update();

  if (millis() - ultimaLectura >= INTERVALO_LECTURA) {
    ultimaLectura = millis();
    leerSensores();
    controlAutomatico();
    aplicarVentilador();
    alarmaLuz();
    mostrarEstado();
  }
}

void leerSensores() {
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println("Error al leer el DHT11");
  } else {
    temperatura = t;
  }
  // LDR hacia 3.3 V y 10 kOhm hacia GND: más luz = más voltaje = lectura más alta
  int crudo = analogRead(PIN_LDR);            // 0 a 4095
  luz = constrain(map(crudo, 0, 4095, 0, 100), 0, 100);
}

// Dentro del horario: modo automático con histéresis de 1 °C.
// Al terminar el horario el ventilador se apaga y el sistema queda en monitoreo;
// desde ahí el switch del dashboard permite encenderlo a mano si hace falta.
void controlAutomatico() {
  bool activo = horario.isActive();

  if (!activo) {
    if (horarioAnterior) {
      ventilador = false;   // fin de la ventana: apagar una sola vez
    }
    horarioAnterior = false;
    return;
  }
  horarioAnterior = true;

  if (temperatura > umbral) {
    ventilador = true;
  } else if (temperatura <= umbral - HISTERESIS) {
    ventilador = false;
  }
  // Entre (umbral - 1) y umbral se mantiene el estado anterior
}

void aplicarVentilador() {
  servo.write(ventilador ? ANGULO_ON : ANGULO_OFF);
}

void alarmaLuz() {
  digitalWrite(PIN_LED, luz > LUZ_ALARMA ? HIGH : LOW);
}

void mostrarEstado() {
  Serial.print("Temp: ");          Serial.print(temperatura);
  Serial.print(" C | Luz: ");      Serial.print(luz);
  Serial.print(" % | Umbral: ");   Serial.print(umbral);
  Serial.print(" | Modo: ");       Serial.print(horario.isActive() ? "AUTO" : "MANUAL");
  Serial.print(" | Ventilador: "); Serial.print(ventilador ? "ON" : "OFF");
  Serial.print(" | Alarma luz: "); Serial.println(luz > LUZ_ALARMA ? "SI" : "NO");
}

// ---------- Callbacks de la nube ----------
void onVentiladorChange() {
  aplicarVentilador();   // responde de inmediato al switch
}

void onUmbralChange() {
  Serial.print("Nuevo umbral: ");
  Serial.println(umbral);
}

void onHorarioChange() {
  Serial.println("Horario actualizado");
}
