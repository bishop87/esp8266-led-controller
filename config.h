#pragma once

// =============================================================
//  config.h — LED Controller ESP8266/ESP12F
//  Modifica qui tutti i parametri senza toccare lo sketch.
// =============================================================

// ----- Versione firmware (aggiorna ad ogni release) ----------
#define FW_VERSION          "1.0.0"

// ----- Pin GPIO -----------------------------------------------
// GPIO12 e GPIO13 sono entrambi sicuri su ESP12F (non influenzano
// il boot, supportano PWM hardware). Cambia qui se necessario.
#define LED_PIN             12      // GPIO12 → gate 2N7000
// #define LED_PIN          13      // alternativa GPIO13

// LED onboard ESP12F (GPIO2, attivo LOW) — indicatore di stato
#define LED_BUILTIN_PIN     2

// ----- PWM ----------------------------------------------------
// ESP8266 analogWrite: range 0-PWMRANGE, freq configurabile
#define PWM_FREQ_HZ         1000   // Hz — compatibile con circuito IRF9540
#define PWM_RANGE           255    // risoluzione 8-bit (0=spento, 255=piena luce)
#define PWM_DEFAULT         255    // brightness al primo avvio (se non salvata in EEPROM)

// ----- WiFiManager --------------------------------------------
// Nome dell'Access Point creato al primo avvio per la configurazione WiFi
#define WIFI_AP_NAME        "LED-Controller-Setup"
// Password AP (min 8 caratteri). Lasciare "" per AP aperto.
#define WIFI_AP_PASSWORD    ""
// Timeout captive portal (secondi). 0 = mai.
#define WIFI_PORTAL_TIMEOUT 180
// Timeout connessione WiFi (secondi)
#define WIFI_CONNECT_TIMEOUT 20

// ----- Hostname -----------------------------------------------
// Accessibile via mDNS come http://<HOSTNAME>.local
#define HOSTNAME            "led-controller"

// ----- OTA ----------------------------------------------------
// Credenziali per la pagina di upload OTA via browser (/update)
#define OTA_WEB_USER        "admin"
#define OTA_WEB_PASSWORD    "ledcontroller"

// ----- EEPROM -------------------------------------------------
// Indirizzo in EEPROM dove salvare la brightness (1 byte)
#define EEPROM_ADDR_BRIGHTNESS  0
// Magic byte per validare dati EEPROM (cambia se cambi la struttura)
#define EEPROM_MAGIC_BYTE       0xAB
#define EEPROM_ADDR_MAGIC       1
#define EEPROM_SIZE             8

// ----- Timing -------------------------------------------------
// Intervallo check reconnessione WiFi (ms)
#define WIFI_RECONNECT_INTERVAL_MS  10000

