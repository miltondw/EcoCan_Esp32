#include "RedApi.h"
#include "../config/Config.h"
#include "../core/Estado.h"
#include "../actuators/ServoControl.h"
#include "../storage/Almacenamiento.h"
#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);

static bool autenticado() {
  const String clave = server.header("X-EcoCan-Key");
  if (clave != EcoConfig::API_KEY || clave.length() < 16) {
    server.send(401, "application/json", "{\"error\":\"Clave del dispositivo incorrecta\"}");
    return false;
  }
  return true;
}
static void enviarError(int codigo, const String &mensaje) {
  server.send(codigo, "application/json", "{\"error\":\"" + mensaje + "\"}");
}
static float porcentaje(float distancia, float vacio, float lleno) {
  if (distancia < 0 || vacio - lleno < 2.0f) return -1.0f;
  return constrain(100.0f * (vacio - distancia) / (vacio - lleno), 0.0f, 100.0f);
}
static String numeroONulo(float n) {
  return n < 0 ? "null" : String(n, 1);
}

static void enviarEstado() {
  if (!autenticado()) return;
  const float pComida = porcentaje(distanciaComida, cfg.comidaVacioCm, cfg.comidaLlenoCm);
  const float pBotellas = porcentaje(distanciaBotellas, cfg.botellasVacioCm, cfg.botellasLlenoCm);
  String json = "{";
  json += "\"conectado\":true,";
  json += "\"ip\":\"" + String(WiFi.getMode() == WIFI_AP ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) + "\",";
  json += "\"modoWifi\":\"" + String(WiFi.getMode() == WIFI_AP ? "AP" : "STA") + "\",";
  json += "\"totalObjetos\":" + String(totalObjetos) + ",";
  json += "\"objetosEnCiclo\":" + String(objetosEnCiclo) + ",";
  json += "\"objetosPorRacion\":" + String(EcoConfig::OBJETOS_POR_RACION) + ",";
  json += "\"racionesAuto\":" + String(racionesAuto) + ",";
  json += "\"racionesManual\":" + String(racionesManual) + ",";
  json += "\"racionesPendientes\":" + String(racionesAutoPendientes) + ",";
  json += "\"sensorDetecta\":" + String(digitalRead(EcoConfig::PIN_IR) == EcoConfig::NIVEL_IR_DETECTADO ? "true" : "false") + ",";
  json += "\"servoOcupado\":" + String(estadoServo != QUIETO ? "true" : "false") + ",";
  json += "\"distanciaComidaCm\":" + numeroONulo(distanciaComida) + ",";
  json += "\"distanciaBotellasCm\":" + numeroONulo(distanciaBotellas) + ",";
  json += "\"nivelComidaPct\":" + numeroONulo(pComida) + ",";
  json += "\"nivelBotellasPct\":" + numeroONulo(pBotellas) + ",";
  json += "\"cerradoUs\":" + String(cfg.cerradoUs) + ",";
  json += "\"abiertoUs\":" + String(cfg.abiertoUs) + ",";
  json += "\"pasoUs\":" + String(cfg.pasoUs) + ",";
  json += "\"demoraPasoMs\":" + String(cfg.demoraPasoMs) + ",";
  json += "\"mantenerAbiertoMs\":" + String(cfg.mantenerAbiertoMs) + ",";
  json += "\"comidaVacioCm\":" + String(cfg.comidaVacioCm, 1) + ",";
  json += "\"comidaLlenoCm\":" + String(cfg.comidaLlenoCm, 1) + ",";
  json += "\"botellasVacioCm\":" + String(cfg.botellasVacioCm, 1) + ",";
  json += "\"botellasLlenoCm\":" + String(cfg.botellasLlenoCm, 1) + ",";
  json += "\"ultimoEvento\":\"" + ultimoEvento + "\"";
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

static bool valoresValidos(const Ajustes &nuevo) {
  return nuevo.cerradoUs >= EcoConfig::SERVO_MIN_US && nuevo.cerradoUs <= EcoConfig::SERVO_MAX_US &&
         nuevo.abiertoUs >= EcoConfig::SERVO_MIN_US && nuevo.abiertoUs <= EcoConfig::SERVO_MAX_US &&
         abs(nuevo.abiertoUs - nuevo.cerradoUs) >= 40 &&
         nuevo.pasoUs >= 2 && nuevo.pasoUs <= 30 &&
         nuevo.demoraPasoMs >= 15 && nuevo.demoraPasoMs <= 50 &&
         nuevo.mantenerAbiertoMs >= 300 && nuevo.mantenerAbiertoMs <= 3000 &&
         nuevo.comidaVacioCm >= 5 && nuevo.comidaVacioCm <= 350 &&
         nuevo.comidaLlenoCm >= 2 && nuevo.comidaLlenoCm <= 300 &&
         nuevo.comidaVacioCm - nuevo.comidaLlenoCm >= 3 &&
         nuevo.botellasVacioCm >= 5 && nuevo.botellasVacioCm <= 350 &&
         nuevo.botellasLlenoCm >= 2 && nuevo.botellasLlenoCm <= 300 &&
         nuevo.botellasVacioCm - nuevo.botellasLlenoCm >= 3;
}

static void configurar() {
  if (!autenticado()) return;
  if (estadoServo != QUIETO) { enviarError(409, "Servo ocupado"); return; }
  const char *requeridos[] = {"cerradoUs", "abiertoUs", "pasoUs", "demoraPasoMs", "mantenerAbiertoMs",
                             "comidaVacioCm", "comidaLlenoCm", "botellasVacioCm", "botellasLlenoCm"};
  for (const char *campo : requeridos)
    if (!server.hasArg(campo)) { enviarError(400, "Falta parametro de configuracion"); return; }
  Ajustes nuevo;
  nuevo.cerradoUs = server.arg("cerradoUs").toInt();
  nuevo.abiertoUs = server.arg("abiertoUs").toInt();
  nuevo.pasoUs = server.arg("pasoUs").toInt();
  nuevo.demoraPasoMs = server.arg("demoraPasoMs").toInt();
  nuevo.mantenerAbiertoMs = server.arg("mantenerAbiertoMs").toInt();
  nuevo.comidaVacioCm = server.arg("comidaVacioCm").toFloat();
  nuevo.comidaLlenoCm = server.arg("comidaLlenoCm").toFloat();
  nuevo.botellasVacioCm = server.arg("botellasVacioCm").toFloat();
  nuevo.botellasLlenoCm = server.arg("botellasLlenoCm").toFloat();
  if (!valoresValidos(nuevo)) { enviarError(400, "Configuracion fuera de rango"); return; }
  cfg = nuevo;
  guardarAjustes();
  aplicarPosicionCerrada();
  ultimoEvento = "Calibracion guardada";
  server.send(200, "application/json", "{\"ok\":true,\"mensaje\":\"Calibracion guardada\"}");
}
static void dispensarManual() {
  if (!autenticado()) return;
  if (!comenzarCiclo(MANUAL)) { enviarError(409, "Servo ocupado o en pausa de seguridad"); return; }
  server.send(200, "application/json", "{\"ok\":true,\"mensaje\":\"Dispensacion manual iniciada\"}");
}
static void probarServo() {
  if (!autenticado()) return;
  if (!comenzarCiclo(PRUEBA)) { enviarError(409, "Servo ocupado o en pausa de seguridad"); return; }
  server.send(200, "application/json", "{\"ok\":true,\"mensaje\":\"Prueba de apertura y cierre iniciada\"}");
}
static void reiniciarEstadisticas() {
  if (!autenticado()) return;
  if (estadoServo != QUIETO) { enviarError(409, "Servo ocupado"); return; }
  totalObjetos = racionesAuto = racionesManual = 0;
  objetosEnCiclo = racionesAutoPendientes = 0;
  guardarContadores();
  ultimoEvento = "Estadisticas reiniciadas";
  server.send(200, "application/json", "{\"ok\":true}");
}

static bool iniciarPuntoAcceso() {
  WiFi.mode(WIFI_AP);
  IPAddress ip(192,168,4,1), puerta(192,168,4,1), mascara(255,255,255,0);
  if (!WiFi.softAPConfig(ip, puerta, mascara)) {
    Serial.println("ERROR al configurar IP fija del AP"); return false;
  }
  if (!WiFi.softAP(EcoConfig::AP_SSID, EcoConfig::AP_PASSWORD, 1, 0, EcoConfig::AP_MAX_CLIENTES)) {
    Serial.println("ERROR al activar red EcoCan"); return false;
  }
  Serial.println("Modo AP activado: " + String(EcoConfig::AP_SSID));
  Serial.println("IP ESP32 fija: " + WiFi.softAPIP().toString());
  return true;
}
static void conectarWifi() {
  if (EcoConfig::MODO_SOLO_AP) { iniciarPuntoAcceso(); return; }
  WiFi.mode(WIFI_STA);
  WiFi.begin(EcoConfig::WIFI_SSID, EcoConfig::WIFI_PASSWORD);
  Serial.printf("Conectando a Wi-Fi 2.4 GHz: %s\n", EcoConfig::WIFI_SSID);
  const unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 15000UL) {
    delay(350); Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi conectado (IP del router): " + WiFi.localIP().toString());
  } else {
    WiFi.disconnect(true);
    Serial.println("\nWi-Fi externo no disponible; activando AP EcoCan.");
    iniciarPuntoAcceso();
  }
}
void imprimirIP() {
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.getMode() == WIFI_AP ? WiFi.softAPIP() : WiFi.localIP());
}
void iniciarRedYApi() {
  conectarWifi();
  const char *cabeceras[] = {"X-EcoCan-Key"};
  server.collectHeaders(cabeceras, 1);
  server.on("/status", HTTP_GET, enviarEstado);
  server.on("/config", HTTP_POST, configurar);
  server.on("/dispensar", HTTP_POST, dispensarManual);
  server.on("/prueba", HTTP_POST, probarServo);
  server.on("/reiniciar", HTTP_POST, reiniciarEstadisticas);
  server.onNotFound([](){ enviarError(404, "Ruta no encontrada"); });
  server.begin();
  Serial.println("EcoCan modular disponible por HTTP en IP indicada.");
}
void atenderClientesHttp() { server.handleClient(); }
