#include "Consola.h"
#include "../config/Config.h"
#include "../core/Estado.h"
#include "../storage/Almacenamiento.h"
#include "../actuators/ServoControl.h"
#include "../network/RedApi.h"

void revisarSerial() {
  static unsigned long ultimaImpresion = 0;
  if (EcoConfig::MOSTRAR_DISTANCIAS_EN_SERIAL &&
      millis() - ultimaImpresion >= EcoConfig::INTERVALO_SERIAL_MS) {
    ultimaImpresion = millis();
    Serial.printf("Comida: %.1f cm | Botellas: %.1f cm\n", distanciaComida, distanciaBotellas);
  }
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == 't' || c == 'T') {
      Serial.printf("TEST LOCAL. GPIO=%u | Cerrado=%d | Abierto=%d us\n",
                    EcoConfig::PIN_SERVO, cfg.cerradoUs, cfg.abiertoUs);
      if (!comenzarCiclo(PRUEBA))
        Serial.println("TEST RECHAZADO: servo ocupado o pausa de 5 segundos.");
    } else if (c == 'a' || c == 'A') {
      if (!posicionarServoParaPrueba(true)) Serial.println("NO DISPONIBLE: servo ocupado o racion pendiente.");
    } else if (c == 'c' || c == 'C') {
      if (!posicionarServoParaPrueba(false)) Serial.println("NO DISPONIBLE: servo ocupado o racion pendiente.");
    } else if (c == 'p' || c == 'P') {
      Serial.printf("PIN=%u | Cerrado=%d | Abierto=%d | Ultimo pulso=%d us | Estado=%d\n",
                    EcoConfig::PIN_SERVO, cfg.cerradoUs, cfg.abiertoUs, pulsoActual, (int)estadoServo);
      imprimirIP();
    } else if (c == 'v' || c == 'V') {
      bool guardoAlgo = false;
      if (distanciaComida > 0 && distanciaComida - cfg.comidaLlenoCm >= 3.0f) {
        cfg.comidaVacioCm = distanciaComida; guardoAlgo = true;
      } else Serial.println("Comida: lectura no valida para calibrar vacio.");
      if (distanciaBotellas > 0 && distanciaBotellas - cfg.botellasLlenoCm >= 3.0f) {
        cfg.botellasVacioCm = distanciaBotellas; guardoAlgo = true;
      } else Serial.println("Botellas: lectura no valida para calibrar vacio.");
      if (guardoAlgo) guardarAjustes();
      Serial.printf("VACIO actual -> Comida: %.1f cm | Botellas: %.1f cm\n",
                    cfg.comidaVacioCm, cfg.botellasVacioCm);
    } else if (c == 'h' || c == 'H') {
      Serial.println("t=ciclo | a=ir abierto | c=ir cerrado | p=estado/IP | v=calibrar vacio | h=ayuda");
    }
  }
}
