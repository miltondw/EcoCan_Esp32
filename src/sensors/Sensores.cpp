#include "Sensores.h"
#include "../config/Config.h"
#include "../core/Estado.h"
#include "../storage/Almacenamiento.h"

static bool sensorOcupado = false;
static unsigned long desdeOcupado = 0;
static unsigned long desdeLibre = 0;
static unsigned long ultimaMedicion = 0;
static bool medirComidaSiguiente = true;

void iniciarSensores() {
  pinMode(EcoConfig::PIN_IR, INPUT);
  pinMode(EcoConfig::PIN_TRIG_COMIDA, OUTPUT);
  pinMode(EcoConfig::PIN_ECHO_COMIDA, INPUT);
  pinMode(EcoConfig::PIN_TRIG_BOTELLAS, OUTPUT);
  pinMode(EcoConfig::PIN_ECHO_BOTELLAS, INPUT);
  digitalWrite(EcoConfig::PIN_TRIG_COMIDA, LOW);
  digitalWrite(EcoConfig::PIN_TRIG_BOTELLAS, LOW);
}

static float distanciaCm(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(3);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  const unsigned long duracion = pulseIn(echo, HIGH, 25000UL);
  if (duracion == 0) return -1.0f;
  const float d = (duracion * 0.0343f) / 2.0f;
  return (d >= 2.0f && d <= 400.0f) ? d : -1.0f;
}

void actualizarUltrasonicos() {
  const unsigned long ahora = millis();
  if (ahora - ultimaMedicion < EcoConfig::INTERVALO_ULTRASONICOS_MS) return;
  ultimaMedicion = ahora;
  if (medirComidaSiguiente) {
    float d = distanciaCm(EcoConfig::PIN_TRIG_COMIDA, EcoConfig::PIN_ECHO_COMIDA);
    if (d > 0) distanciaComida = distanciaComida < 0 ? d : 0.65f * distanciaComida + 0.35f * d;
  } else {
    float d = distanciaCm(EcoConfig::PIN_TRIG_BOTELLAS, EcoConfig::PIN_ECHO_BOTELLAS);
    if (d > 0) distanciaBotellas = distanciaBotellas < 0 ? d : 0.65f * distanciaBotellas + 0.35f * d;
  }
  medirComidaSiguiente = !medirComidaSiguiente;
}

static void registrarObjeto() {
  totalObjetos++;
  objetosEnCiclo++;
  ultimoEvento = "Objeto detectado";
  Serial.printf("Objeto registrado. Ciclo: %u/%u; Total: %lu\n",
                objetosEnCiclo, EcoConfig::OBJETOS_POR_RACION, (unsigned long)totalObjetos);
  if (objetosEnCiclo >= EcoConfig::OBJETOS_POR_RACION) {
    objetosEnCiclo = 0;
    if (racionesAutoPendientes < 5) {
      racionesAutoPendientes++;
      ultimoEvento = "3 detecciones: racion pendiente";
    } else {
      ultimoEvento = "Cola de raciones llena: revisar sistema";
    }
  }
  guardarContadores();
}

void actualizarInfrarrojo() {
  const bool veObjeto = digitalRead(EcoConfig::PIN_IR) == EcoConfig::NIVEL_IR_DETECTADO;
  const unsigned long ahora = millis();
  if (!sensorOcupado) {
    if (veObjeto) {
      if (desdeOcupado == 0) desdeOcupado = ahora;
      if (ahora - desdeOcupado >= EcoConfig::IR_ESTABLE_MS) {
        sensorOcupado = true;
        desdeLibre = 0;
        registrarObjeto();
      }
    } else desdeOcupado = 0;
  } else {
    if (!veObjeto) {
      if (desdeLibre == 0) desdeLibre = ahora;
      if (ahora - desdeLibre >= EcoConfig::IR_LIBRE_MS) {
        sensorOcupado = false;
        desdeOcupado = 0;
      }
    } else desdeLibre = 0;
  }
}
