#pragma once
#include <Arduino.h>
#include "../config/Config.h"

struct Ajustes {
  int cerradoUs = EcoConfig::SERVO_CERRADO_US;
  int abiertoUs = EcoConfig::SERVO_ABIERTO_US;
  int pasoUs = EcoConfig::SERVO_PASO_US;
  int demoraPasoMs = EcoConfig::SERVO_PAUSA_PASO_MS;
  int mantenerAbiertoMs = EcoConfig::SERVO_ABIERTO_DURANTE_MS;
  float comidaVacioCm = 35.0f;
  float comidaLlenoCm = 8.0f;
  float botellasVacioCm = 55.0f;
  float botellasLlenoCm = 12.0f;
};

extern Ajustes cfg;
extern uint32_t totalObjetos;
extern uint32_t racionesAuto;
extern uint32_t racionesManual;
extern uint8_t objetosEnCiclo;
extern uint8_t racionesAutoPendientes;
extern String ultimoEvento;

extern float distanciaComida;
extern float distanciaBotellas;

enum EstadoServo { QUIETO, ABRIENDO, ESPERANDO_ABIERTO, CERRANDO };
enum TipoCiclo { AUTO, MANUAL, PRUEBA };
extern EstadoServo estadoServo;
extern TipoCiclo tipoCiclo;
extern int pulsoActual;
extern unsigned long siguienteRacionPermitida;
