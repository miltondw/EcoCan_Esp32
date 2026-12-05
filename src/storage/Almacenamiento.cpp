#include "Almacenamiento.h"
#include "../config/Config.h"
#include "../core/Estado.h"
#include <Preferences.h>

static Preferences prefs;

void cargarDatos() {
  prefs.begin("ecocan", false);
  totalObjetos = prefs.getUInt("objetos", 0);
  racionesAuto = prefs.getUInt("auto", 0);
  racionesManual = prefs.getUInt("manual", 0);

  cfg.cerradoUs = prefs.getInt("cerrado", EcoConfig::SERVO_CERRADO_US);
  cfg.abiertoUs = prefs.getInt("abierto", EcoConfig::SERVO_ABIERTO_US);
  cfg.pasoUs = prefs.getInt("paso", EcoConfig::SERVO_PASO_US);
  cfg.demoraPasoMs = prefs.getInt("demora", EcoConfig::SERVO_PAUSA_PASO_MS);
  cfg.mantenerAbiertoMs = prefs.getInt("espera", EcoConfig::SERVO_ABIERTO_DURANTE_MS);
  cfg.comidaVacioCm = prefs.getFloat("cVacio", 35.0f);
  cfg.comidaLlenoCm = prefs.getFloat("cLleno", 8.0f);
  cfg.botellasVacioCm = prefs.getFloat("bVacio", 55.0f);
  cfg.botellasLlenoCm = prefs.getFloat("bLleno", 12.0f);

  if (EcoConfig::PRIORIZAR_POSICIONES_DEL_CODIGO) {
    cfg.cerradoUs = EcoConfig::SERVO_CERRADO_US;
    cfg.abiertoUs = EcoConfig::SERVO_ABIERTO_US;
    cfg.pasoUs = EcoConfig::SERVO_PASO_US;
    cfg.demoraPasoMs = EcoConfig::SERVO_PAUSA_PASO_MS;
    cfg.mantenerAbiertoMs = EcoConfig::SERVO_ABIERTO_DURANTE_MS;
    // Guardar solo si cambio para no escribir la memoria flash a cada inicio.
    if (prefs.getInt("cerrado", -1) != cfg.cerradoUs) prefs.putInt("cerrado", cfg.cerradoUs);
    if (prefs.getInt("abierto", -1) != cfg.abiertoUs) prefs.putInt("abierto", cfg.abiertoUs);
    if (prefs.getInt("paso", -1) != cfg.pasoUs) prefs.putInt("paso", cfg.pasoUs);
    if (prefs.getInt("demora", -1) != cfg.demoraPasoMs) prefs.putInt("demora", cfg.demoraPasoMs);
    if (prefs.getInt("espera", -1) != cfg.mantenerAbiertoMs) prefs.putInt("espera", cfg.mantenerAbiertoMs);
    Serial.println("Servo: posiciones cargadas desde Config.h");
  }

  // Salvaguardas frente a preferencias antiguas o corruptas.
  if (cfg.cerradoUs < EcoConfig::SERVO_MIN_US || cfg.cerradoUs > EcoConfig::SERVO_MAX_US)
    cfg.cerradoUs = EcoConfig::SERVO_CERRADO_US;
  if (cfg.abiertoUs < EcoConfig::SERVO_MIN_US || cfg.abiertoUs > EcoConfig::SERVO_MAX_US)
    cfg.abiertoUs = EcoConfig::SERVO_ABIERTO_US;
  if (abs(cfg.abiertoUs - cfg.cerradoUs) < 40) {
    cfg.cerradoUs = EcoConfig::SERVO_CERRADO_US;
    cfg.abiertoUs = EcoConfig::SERVO_ABIERTO_US;
  }
  if (cfg.pasoUs < 2 || cfg.pasoUs > 30) cfg.pasoUs = EcoConfig::SERVO_PASO_US;
  if (cfg.demoraPasoMs < 15 || cfg.demoraPasoMs > 50) cfg.demoraPasoMs = EcoConfig::SERVO_PAUSA_PASO_MS;
  if (cfg.mantenerAbiertoMs < 300 || cfg.mantenerAbiertoMs > 3000)
    cfg.mantenerAbiertoMs = EcoConfig::SERVO_ABIERTO_DURANTE_MS;
}

void guardarContadores() {
  prefs.putUInt("objetos", totalObjetos);
  prefs.putUInt("auto", racionesAuto);
  prefs.putUInt("manual", racionesManual);
}

void guardarAjustes() {
  prefs.putInt("cerrado", cfg.cerradoUs);
  prefs.putInt("abierto", cfg.abiertoUs);
  prefs.putInt("paso", cfg.pasoUs);
  prefs.putInt("demora", cfg.demoraPasoMs);
  prefs.putInt("espera", cfg.mantenerAbiertoMs);
  prefs.putFloat("cVacio", cfg.comidaVacioCm);
  prefs.putFloat("cLleno", cfg.comidaLlenoCm);
  prefs.putFloat("bVacio", cfg.botellasVacioCm);
  prefs.putFloat("bLleno", cfg.botellasLlenoCm);
}
