// =============================================================
//  led_controller.ino — ESP8266/ESP12F LED PWM Controller
//
//  Librerie richieste (Library Manager o GitHub):
//    - WiFiManager          (tzapu/WiFiManager)
//    - ESPAsyncWebServer    (me-no-dev/ESPAsyncWebServer)
//    - ESPAsyncTCP          (me-no-dev/ESPAsyncTCP)
//    - ElegantOTA           (ayushsharma82/ElegantOTA)
//    - ArduinoJson          (bblanchon/ArduinoJson) >= 6.x
//
//  Board: "Generic ESP8266 Module" o "ESP8266 Boards > ESP-12E/F"
//  Flash size: 4MB (FS: 1MB) — necessario per OTA
// =============================================================

#include <Arduino.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESPAsyncWebServer.h>
#include <ElegantOTA.h>
#include <ArduinoJson.h>

#include "config.h"
#include "web_ui.h"

// =============================================================
//  Stato globale
// =============================================================
struct LedState {
  bool on;
  uint8_t brightness;   // 0-255
};

static LedState state = { true, PWM_DEFAULT };

// =============================================================
//  Web server asincrono
// =============================================================
AsyncWebServer server(80);

// =============================================================
//  Prototipi
// =============================================================
void     applyLed();
void     saveBrightness(uint8_t value);
uint8_t  loadBrightness();
void     setupLed();
void     setupWifi();
void     setupMDNS();
void     setupOTA();
void     setupRoutes();
void     sendJson(AsyncWebServerRequest* req, int code, const String& json);
String   buildStatusJson();
String   buildInfoJson();
void     blinkBuiltin(int times, int ms);
String   formatUptime(uint32_t seconds);

// =============================================================
//  SETUP
// =============================================================
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println(F("=== LED Controller v") + String(FW_VERSION) + F(" ==="));

  // LED builtin come indicatore di stato (attivo LOW su ESP12F)
  pinMode(LED_BUILTIN_PIN, OUTPUT);
  digitalWrite(LED_BUILTIN_PIN, LOW);   // acceso durante boot

  setupLed();
  setupWifi();
  setupMDNS();
  setupOTA();
  setupRoutes();

  server.begin();
  Serial.println(F("[HTTP] Server avviato"));
  Serial.print(F("[HTTP] http://"));
  Serial.println(WiFi.localIP());
  Serial.print(F("[HTTP] http://"));
  Serial.print(HOSTNAME);
  Serial.println(F(".local"));

  // Boot completato: LED builtin spento
  digitalWrite(LED_BUILTIN_PIN, HIGH);
  blinkBuiltin(3, 100);   // 3 lampeggi rapidi = pronto
}

// =============================================================
//  LOOP
// =============================================================
void loop() {
  // mDNS update (necessario)
  MDNS.update();

  // ElegantOTA update
  ElegantOTA.loop();

  // Reconnect WiFi se disconnesso
  static uint32_t lastWifiCheck = 0;
  if (millis() - lastWifiCheck > WIFI_RECONNECT_INTERVAL_MS) {
    lastWifiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println(F("[WiFi] Connessione persa, riconnessione..."));
      digitalWrite(LED_BUILTIN_PIN, LOW);
      WiFi.reconnect();
      uint32_t t = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t < WIFI_CONNECT_TIMEOUT * 1000UL) {
        delay(200);
        ESP.wdtFeed();
      }
      if (WiFi.status() == WL_CONNECTED) {
        Serial.println(F("[WiFi] Riconnesso: ") + WiFi.localIP().toString());
        MDNS.begin(HOSTNAME);
      } else {
        Serial.println(F("[WiFi] Riconnessione fallita"));
      }
      digitalWrite(LED_BUILTIN_PIN, HIGH);
    }
  }

  ESP.wdtFeed();
  yield();
}

// =============================================================
//  LED: applica stato corrente al pin PWM
// =============================================================
void applyLed() {
  uint16_t pwmVal = state.on ? state.brightness : 0;
  analogWrite(LED_PIN, pwmVal);
}

// =============================================================
//  EEPROM: salva/carica brightness
// =============================================================
void saveBrightness(uint8_t value) {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.write(EEPROM_ADDR_MAGIC,      EEPROM_MAGIC_BYTE);
  EEPROM.write(EEPROM_ADDR_BRIGHTNESS, value);
  EEPROM.commit();
  EEPROM.end();
}

uint8_t loadBrightness() {
  EEPROM.begin(EEPROM_SIZE);
  uint8_t magic = EEPROM.read(EEPROM_ADDR_MAGIC);
  uint8_t value = EEPROM.read(EEPROM_ADDR_BRIGHTNESS);
  EEPROM.end();
  // Se magic byte non corrisponde: prima accensione, usa default
  if (magic != EEPROM_MAGIC_BYTE || value == 0) return PWM_DEFAULT;
  return value;
}

// =============================================================
//  SETUP LED
// =============================================================
void setupLed() {
  pinMode(LED_PIN, OUTPUT);
  analogWriteFreq(PWM_FREQ_HZ);
  analogWriteRange(PWM_RANGE);

  state.brightness = loadBrightness();
  state.on = true;
  applyLed();

  Serial.print(F("[LED] GPIO")); Serial.print(LED_PIN);
  Serial.print(F("  brightness=")); Serial.print(state.brightness);
  Serial.print(F("  freq=")); Serial.print(PWM_FREQ_HZ);
  Serial.println(F(" Hz"));
}

// =============================================================
//  SETUP WIFI is defined in wifi.cpp to avoid include conflicts
// =============================================================
void setupWifi(); // prototype

// =============================================================
//  SETUP mDNS
// =============================================================
void setupMDNS() {
  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.print(F("[mDNS] http://")); Serial.print(HOSTNAME); Serial.println(F(".local"));
  } else {
    Serial.println(F("[mDNS] Avvio fallito"));
  }
}

// =============================================================
//  SETUP OTA (ElegantOTA via web + ArduinoOTA via IDE)
// =============================================================
void setupOTA() {
  // ElegantOTA: upload .bin via browser su /update
  // Protetto da username/password definiti in config.h
  ElegantOTA.begin(&server, OTA_WEB_USER, OTA_WEB_PASSWORD);

  ElegantOTA.onStart([]() {
    Serial.println(F("[OTA] Upload avviato"));
    // Spegni LED durante flash per evitare disturbi
    analogWrite(LED_PIN, 0);
    digitalWrite(LED_BUILTIN_PIN, LOW);
  });

  ElegantOTA.onEnd([](bool success) {
    if (success) {
      Serial.println(F("[OTA] Upload completato — riavvio"));
    } else {
      Serial.println(F("[OTA] Upload fallito"));
      applyLed();   // ripristina LED
      digitalWrite(LED_BUILTIN_PIN, HIGH);
    }
  });

  Serial.println(F("[OTA] ElegantOTA pronto su /update"));
}

// =============================================================
//  SETUP ROUTES API + pagina web
// =============================================================
void setupRoutes() {

  // --- CORS preflight (per chiamate da altri domini/tool) ---
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin",  "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");

  // --- Pagina web principale ---
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html", HTML_PAGE);
  });

  // --- GET /api/status ---
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest* req) {
    sendJson(req, 200, buildStatusJson());
  });

  // --- GET /api/info ---
  server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest* req) {
    sendJson(req, 200, buildInfoJson());
  });

  // --- POST /api/on ---
  server.on("/api/on", HTTP_POST, [](AsyncWebServerRequest* req) {
    state.on = true;
    if (state.brightness == 0) state.brightness = PWM_DEFAULT;
    applyLed();
    Serial.println(F("[API] LED ON"));
    sendJson(req, 200, buildStatusJson());
  });

  // --- POST /api/off ---
  server.on("/api/off", HTTP_POST, [](AsyncWebServerRequest* req) {
    state.on = false;
    applyLed();
    Serial.println(F("[API] LED OFF"));
    sendJson(req, 200, buildStatusJson());
  });

  // --- POST /api/brightness ---
  // Body JSON: {"value": 0-255}
  // oppure query param: /api/brightness?value=128
  server.on("/api/brightness", HTTP_POST,
    [](AsyncWebServerRequest* req) {
      // Gestione query param (fallback se no body)
      if (req->hasParam("value")) {
        int v = req->getParam("value")->value().toInt();
        v = constrain(v, 0, 255);
        state.brightness = (uint8_t)v;
        state.on = (v > 0);
        applyLed();
        saveBrightness(state.brightness);
        Serial.print(F("[API] Brightness (param)=")); Serial.println(v);
        sendJson(req, 200, buildStatusJson());
      }
      // body JSON gestito sotto con onBody
    },
    nullptr,  // upload handler non necessario qui
    [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
      // Gestione body JSON
      if (req->hasParam("value")) return;  // già gestito sopra
      StaticJsonDocument<64> doc;
      DeserializationError err = deserializeJson(doc, data, len);
      if (err || !doc.containsKey("value")) {
        sendJson(req, 400, F("{\"error\":\"Body JSON non valido. Atteso: {\\\"value\\\": 0-255}\"}"));
        return;
      }
      int v = constrain((int)doc["value"], 0, 255);
      state.brightness = (uint8_t)v;
      state.on = (v > 0);
      applyLed();
      saveBrightness(state.brightness);
      Serial.print(F("[API] Brightness (JSON)=")); Serial.println(v);
      sendJson(req, 200, buildStatusJson());
    }
  );

  // --- OPTIONS (CORS preflight) ---
  server.on("/api/brightness", HTTP_OPTIONS, [](AsyncWebServerRequest* req) {
    req->send(204);
  });

  // --- 404 ---
  server.onNotFound([](AsyncWebServerRequest* req) {
    if (req->method() == HTTP_OPTIONS) { req->send(204); return; }
    sendJson(req, 404, F("{\"error\":\"Endpoint non trovato\"}"));
  });
}

// =============================================================
//  Helper: invia risposta JSON
// =============================================================
void sendJson(AsyncWebServerRequest* req, int code, const String& json) {
  req->send(code, "application/json", json);
}

// =============================================================
//  Costruisce JSON /api/status
// =============================================================
String buildStatusJson() {
  StaticJsonDocument<128> doc;
  doc["on"]         = state.on;
  doc["brightness"] = state.brightness;
  doc["brightness_pct"] = (int)round((float)state.brightness / 255.0f * 100.0f);
  String out;
  serializeJson(doc, out);
  return out;
}

// =============================================================
//  Costruisce JSON /api/info
// =============================================================
String buildInfoJson() {
  StaticJsonDocument<256> doc;
  doc["fw_version"] = FW_VERSION;
  doc["hostname"]   = HOSTNAME;
  doc["ip"]         = WiFi.localIP().toString();
  doc["rssi"]       = WiFi.RSSI();
  doc["free_heap"]  = ESP.getFreeHeap();
  doc["uptime_s"]   = (uint32_t)(millis() / 1000UL);
  doc["chip_id"]    = String(ESP.getChipId(), HEX);
  doc["flash_kb"]   = ESP.getFlashChipSize() / 1024;
  String out;
  serializeJson(doc, out);
  return out;
}

// =============================================================
//  Utility: lampeggia LED builtin
// =============================================================
void blinkBuiltin(int times, int ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_BUILTIN_PIN, LOW);  delay(ms);
    digitalWrite(LED_BUILTIN_PIN, HIGH); delay(ms);
  }
}
