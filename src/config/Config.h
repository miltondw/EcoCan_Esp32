#pragma once
#include <Arduino.h>

// =============================================================
// ECOCAN - CAMBIA AQUI TUS PINES, PULSOS Y PARAMETROS.
// =============================================================
namespace EcoConfig {
  // SERVOMOTOR HS-311 (GPIO18: comprobado en tus pruebas).
  constexpr uint8_t PIN_SERVO = 18;
  constexpr int SERVO_MIN_US = 600;   // Limite de CONFIGURACION, no garantiza limite mecanico.
  constexpr int SERVO_MAX_US = 2400;  // No hace falta explorar todo el rango.

  // POSICIONES INICIALES. Comenzar sin paleta y sin croquetas.
  // Reubica mecanicamente el brazo para que 1450 us cierre el tubo.
  constexpr int SERVO_CERRADO_US = 1450;
  constexpr int SERVO_ABIERTO_US = 1650;
  constexpr int SERVO_PASO_US = 10;
  constexpr int SERVO_PAUSA_PASO_MS = 20;
  constexpr int SERVO_ABIERTO_DURANTE_MS = 700;

  // true = estas constantes se aplican CADA VEZ que el ESP32 arranca.
  //          Next.js puede calibrar durante la sesion, pero al reiniciar
  //          volveran a los valores de este archivo.
  // false = se conserva la ultima calibracion guardada desde Next.js.
  constexpr bool PRIORIZAR_POSICIONES_DEL_CODIGO = true;

  // SENSORES
  constexpr uint8_t PIN_IR = 35;
  constexpr uint8_t PIN_TRIG_COMIDA = 25;
  constexpr uint8_t PIN_ECHO_COMIDA = 26;
  constexpr uint8_t PIN_TRIG_BOTELLAS = 27;
  constexpr uint8_t PIN_ECHO_BOTELLAS = 14;
  constexpr uint8_t NIVEL_IR_DETECTADO = LOW;
  constexpr unsigned long IR_ESTABLE_MS = 20;
  constexpr unsigned long IR_LIBRE_MS = 300;
  constexpr uint8_t OBJETOS_POR_RACION = 3;
  constexpr unsigned long PAUSA_RACIONES_MS = 5000;
  constexpr unsigned long INTERVALO_ULTRASONICOS_MS = 300;
  constexpr unsigned long INTERVALO_SERIAL_MS = 2000;
  constexpr bool MOSTRAR_DISTANCIAS_EN_SERIAL = true;

  // WIFI. Deja true para crear SIEMPRE la red EcoCan local.
  constexpr bool MODO_SOLO_AP = true;
  constexpr char WIFI_SSID[] = "TU_WIFI_2_4_GHZ";
  constexpr char WIFI_PASSWORD[] = "TU_CLAVE_WIFI";
  constexpr char AP_SSID[] = "EcoCan";
  constexpr char AP_PASSWORD[] = "EcoCan2026!"; // >=8 caracteres
  constexpr uint8_t AP_MAX_CLIENTES = 8;
  // El ESP32 usa IP fija 192.168.4.1 en modo AP.

  // REEMPLAZAR POR UNA CLAVE PRIVADA Y COLOCAR LA MISMA EN .env.local
  // ECOCAN_DEVICE_KEY=<esta misma clave>
  constexpr char API_KEY[] = "";
}
