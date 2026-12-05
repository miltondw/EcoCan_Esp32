/*
  EcoCan Fase 2 - Firmware modular.
  Configuracion centralizada en Config.h.
  Mantiene API para Next.js: /status, /config, /dispensar, /prueba, /reiniciar.
  ATENCION: pruebas del servo sin paleta ni croquetas hasta calibrar.
*/
#include "src/config/Config.h"
#include "src/core/Estado.h"
#include "src/storage/Almacenamiento.h"
#include "src/sensors/Sensores.h"
#include "src/actuators/ServoControl.h"
#include "src/network/RedApi.h"
#include "src/console/Consola.h"

void setup() {
  Serial.begin(115200);
  cargarDatos();
  iniciarSensores();
  iniciarServo();
  iniciarRedYApi();
  Serial.println("Monitor 115200: t=ciclo, a=abrir, c=cerrar, p=estado, v=vacio, h=ayuda.");
}

void loop() {
  atenderClientesHttp();
  actualizarInfrarrojo();
  actualizarServo();
  actualizarUltrasonicos();
  revisarSerial();
  delay(2);
}
