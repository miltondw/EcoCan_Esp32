#include "Estado.h"

Ajustes cfg;
uint32_t totalObjetos = 0;
uint32_t racionesAuto = 0;
uint32_t racionesManual = 0;
uint8_t objetosEnCiclo = 0;
uint8_t racionesAutoPendientes = 0;
String ultimoEvento = "Sistema iniciado";
float distanciaComida = -1.0f;
float distanciaBotellas = -1.0f;
EstadoServo estadoServo = QUIETO;
TipoCiclo tipoCiclo = PRUEBA;
int pulsoActual = EcoConfig::SERVO_CERRADO_US;
unsigned long siguienteRacionPermitida = 0;
