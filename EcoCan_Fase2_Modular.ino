/*
  EcoCan Fase 2 - Firmware modular.
  Configuracion centralizada en Config.h.
  Mantiene API para Next.js: /status, /config, /dispensar, /prueba, /reiniciar.
  ATENCION: pruebas del servo sin paleta ni croquetas hasta calibrar.
*/
#include "Config.h"
#include "Estado.h"
#include "Almacenamiento.h"
#include "Sensores.h"
#include "ServoControl.h"
#include "RedApi.h"
#include "Consola.h"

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
