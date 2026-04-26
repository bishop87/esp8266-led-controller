#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include "config.h"

// Forward declaration if needed, but the original file uses them directly from config.h
void setupWifi() {
  WiFi.hostname(HOSTNAME);
  WiFiManager wm;

  // Timeout captive portal
  if (WIFI_PORTAL_TIMEOUT > 0) wm.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT);

  // Mostra messaggio su Serial mentre il portale è attivo
  wm.setAPCallback([](WiFiManager* wm) {
    Serial.println(F("[WiFi] Portale configurazione attivo"));
    Serial.print(F("[WiFi] Connettiti all'AP: ")); Serial.println(WIFI_AP_NAME);
    Serial.println(F("[WiFi] Poi apri http://192.168.4.1"));
    // Lampeggio lento durante attesa configurazione
    for (int i = 0; i < 6; i++) {
      digitalWrite(LED_BUILTIN_PIN, LOW); delay(500);
      digitalWrite(LED_BUILTIN_PIN, HIGH); delay(500);
      ESP.wdtFeed();
    }
  });

  // Tentativo connessione; se fallisce o primo avvio -> AP captive portal
  bool connected;
  if (strlen(WIFI_AP_PASSWORD) > 0) {
    connected = wm.autoConnect(WIFI_AP_NAME, WIFI_AP_PASSWORD);
  } else {
    connected = wm.autoConnect(WIFI_AP_NAME);
  }

  if (!connected) {
    Serial.println(F("[WiFi] Connessione fallita/timeout — riavvio"));
    delay(1000);
    ESP.restart();
  }

  Serial.print(F("[WiFi] Connesso: "));
  Serial.println(WiFi.localIP());
  Serial.print(F("[WiFi] RSSI: "));
  Serial.print(WiFi.RSSI());
  Serial.println(F(" dBm"));
}
