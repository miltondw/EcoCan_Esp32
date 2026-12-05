#include "ServoControl.h"
#include "../config/Config.h"
#include "../core/Estado.h"
#include "../storage/Almacenamiento.h"
#include <ESP32Servo.h>

static Servo servo;
static unsigned long ultimoPaso = 0;
static unsigned long inicioEspera = 0;

void iniciarServo() {
  servo.setPeriodHertz(50);
  servo.attach(EcoConfig::PIN_SERVO, EcoConfig::SERVO_MIN_US, EcoConfig::SERVO_MAX_US);
  pulsoActual = cfg.cerradoUs;
  servo.writeMicroseconds(pulsoActual);
  Serial.printf("Servo GPIO %u | Cerrado: %d us | Abierto: %d us\n",
                EcoConfig::PIN_SERVO, cfg.cerradoUs, cfg.abiertoUs);
}

void aplicarPosicionCerrada() {
  if (estadoServo != QUIETO) return;
  pulsoActual = cfg.cerradoUs;
  servo.writeMicroseconds(pulsoActual);
}

bool posicionarServoParaPrueba(bool abierto) {
  if (estadoServo != QUIETO || racionesAutoPendientes > 0) return false;
  pulsoActual = abierto ? cfg.abiertoUs : cfg.cerradoUs;
  servo.writeMicroseconds(pulsoActual);
  Serial.printf("POSICION DIRECTA: %s -> %d us (NO hay confirmacion fisica)\n",
                abierto ? "ABIERTO" : "CERRADO", pulsoActual);
  return true;
}

bool comenzarCiclo(TipoCiclo tipo) {
  if (estadoServo != QUIETO) return false;
  if ((int32_t)(millis() - siguienteRacionPermitida) < 0) return false;
  tipoCiclo = tipo;
  estadoServo = ABRIENDO;
  pulsoActual = cfg.cerradoUs;
  servo.writeMicroseconds(pulsoActual);
  ultimoPaso = millis();
  ultimoEvento = tipo == AUTO ? "Abriendo: racion automatica" :
                 tipo == MANUAL ? "Abriendo: racion manual" : "Prueba del servo";
  Serial.println(ultimoEvento);
  Serial.printf("SERVO INICIA: GPIO %u, %d -> %d us\n",
                EcoConfig::PIN_SERVO, cfg.cerradoUs, cfg.abiertoUs);
  return true;
}

void actualizarServo() {
  const unsigned long ahora = millis();
  if (estadoServo == QUIETO) {
    if (racionesAutoPendientes > 0 && (int32_t)(ahora - siguienteRacionPermitida) >= 0) {
      if (comenzarCiclo(AUTO)) racionesAutoPendientes--;
    }
    return;
  }
  if (estadoServo == ESPERANDO_ABIERTO) {
    if (ahora - inicioEspera >= (unsigned long)cfg.mantenerAbiertoMs)
      estadoServo = CERRANDO;
    return;
  }
  if (ahora - ultimoPaso < (unsigned long)cfg.demoraPasoMs) return;
  ultimoPaso = ahora;
  const int objetivo = estadoServo == ABRIENDO ? cfg.abiertoUs : cfg.cerradoUs;
  if (pulsoActual < objetivo) pulsoActual = min(pulsoActual + cfg.pasoUs, objetivo);
  else if (pulsoActual > objetivo) pulsoActual = max(pulsoActual - cfg.pasoUs, objetivo);
  servo.writeMicroseconds(pulsoActual);

  if (pulsoActual == objetivo) {
    if (estadoServo == ABRIENDO) {
      estadoServo = ESPERANDO_ABIERTO;
      inicioEspera = ahora;
      Serial.printf("SERVO ABIERTO: pulso %d us (posicion ordenada)\n", pulsoActual);
    } else {
      estadoServo = QUIETO;
      siguienteRacionPermitida = ahora + EcoConfig::PAUSA_RACIONES_MS;
      if (tipoCiclo == AUTO) racionesAuto++;
      if (tipoCiclo == MANUAL) racionesManual++;
      if (tipoCiclo != PRUEBA) guardarContadores();
      ultimoEvento = tipoCiclo == PRUEBA ? "Prueba finalizada" : "Ciclo de dosificacion finalizado";
      Serial.printf("SERVO CERRADO: pulso %d us (posicion ordenada)\n", pulsoActual);
      Serial.println(ultimoEvento);
    }
  }
}
