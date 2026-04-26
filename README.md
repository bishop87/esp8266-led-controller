# LED Controller — ESP8266/ESP12F
**Firmware v1.0.0** · Controllo PWM striscia LED 12V via WiFi

---

## Hardware

### Schema circuito
```
ESP8266 GPIO12 ──[470Ω]── Gate(2N7000)
                           Source(2N7000) ── GND
                           Drain(2N7000)  ──┬── Gate(IRF9540)
                                            └── [10kΩ] ── +12V

+12V ─────────────────────────── Source(IRF9540)
                                  Drain(IRF9540) ── LED strip (+)
GND  ──────────────────────────── LED strip (−)
```

### Pin utilizzati
| GPIO | Funzione | Note |
|------|----------|------|
| GPIO12 | PWM → Gate 2N7000 | Configurabile in `config.h` |
| GPIO2  | LED builtin (stato) | Attivo LOW, indicatore visivo |

### Logica di controllo
- `GPIO HIGH (3.3V)` → 2N7000 ON → Gate IRF9540 ≈ 0V → Vgs = −12V → **LED accesi**
- `GPIO LOW (0V)` → 2N7000 OFF → Gate IRF9540 = 12V → Vgs = 0V → **LED spenti**

---

## Setup e installazione

### 1. Librerie Arduino IDE
Installa tramite Library Manager o GitHub:

| Libreria | Autore | Fonte |
|----------|--------|-------|
| WiFiManager | tzapu | Library Manager |
| ESPAsyncWebServer | me-no-dev | GitHub |
| ESPAsyncTCP | me-no-dev | GitHub |
| ElegantOTA | ayushsharma82 | Library Manager |
| ArduinoJson | bblanchon | Library Manager (≥6.x) |

### 2. Configurazione board
- **Board:** `Generic ESP8266 Module` o `ESP-12E/F`
- **Flash size:** `4MB (FS:1MB OTA:~1019KB)` — obbligatorio per OTA
- **CPU:** 80MHz (160MHz opzionale)
- **Upload speed:** 115200

### 3. Prima accensione
Al primo avvio (o dopo reset credenziali WiFi) l'ESP crea un Access Point:
```
SSID: LED-Controller-Setup
Password: (aperto)
```
1. Connettiti all'AP con smartphone o PC
2. Si apre automaticamente il captive portal (o vai su `http://192.168.4.1`)
3. Seleziona la tua rete WiFi e inserisci la password
4. L'ESP si riavvia e si connette alla rete

### 4. Accesso
Dopo la connessione WiFi:
- **Pagina web:** `http://led-controller.local` oppure `http://<IP>`
- **API:** `http://led-controller.local/api/...`

---

## API REST

Base URL: `http://led-controller.local` (o IP diretto)

Tutte le risposte sono in **JSON**. Headers CORS inclusi (accesso da qualsiasi origine).

---

### `GET /api/status`
Restituisce lo stato corrente dei LED.

**Risposta:**
```json
{
  "on": true,
  "brightness": 128,
  "brightness_pct": 50
}
```

| Campo | Tipo | Descrizione |
|-------|------|-------------|
| `on` | bool | `true` se i LED sono accesi |
| `brightness` | int 0–255 | Valore PWM assoluto |
| `brightness_pct` | int 0–100 | Percentuale luminosità |

**Esempio:**
```bash
curl http://led-controller.local/api/status
```

---

### `POST /api/on`
Accende i LED alla brightness precedentemente impostata.

**Risposta:** stesso formato di `/api/status`

**Esempio:**
```bash
curl -X POST http://led-controller.local/api/on
```

---

### `POST /api/off`
Spegne i LED (brightness mantenuta in memoria per la riaccensione).

**Risposta:** stesso formato di `/api/status`

**Esempio:**
```bash
curl -X POST http://led-controller.local/api/off
```

---

### `POST /api/brightness`
Imposta la luminosità. Valore `0` spegne i LED; qualsiasi valore >0 li accende.
La brightness è salvata in EEPROM e ripristinata al riavvio.

**Body JSON:**
```json
{ "value": 128 }
```

| Campo | Tipo | Descrizione |
|-------|------|-------------|
| `value` | int 0–255 | 0=spento, 255=massima luminosità |

**In alternativa, query param:**
```
POST /api/brightness?value=128
```

**Risposta:** stesso formato di `/api/status`

**Esempi:**
```bash
# Via JSON body
curl -X POST http://led-controller.local/api/brightness \
     -H "Content-Type: application/json" \
     -d '{"value": 128}'

# Via query param
curl -X POST "http://led-controller.local/api/brightness?value=128"

# Spegni con brightness
curl -X POST http://led-controller.local/api/brightness \
     -H "Content-Type: application/json" \
     -d '{"value": 0}'
```

---

### `GET /api/info`
Informazioni di sistema.

**Risposta:**
```json
{
  "fw_version": "1.0.0",
  "hostname": "led-controller",
  "ip": "192.168.1.42",
  "rssi": -58,
  "free_heap": 32768,
  "uptime_s": 3600,
  "chip_id": "a1b2c3",
  "flash_kb": 4096
}
```

| Campo | Tipo | Descrizione |
|-------|------|-------------|
| `fw_version` | string | Versione firmware |
| `hostname` | string | Hostname mDNS |
| `ip` | string | Indirizzo IP corrente |
| `rssi` | int | Potenza segnale WiFi (dBm) |
| `free_heap` | int | RAM libera (bytes) |
| `uptime_s` | int | Secondi dall'ultimo avvio |
| `chip_id` | string | ID chip ESP8266 (hex) |
| `flash_kb` | int | Dimensione flash (KB) |

**Esempio:**
```bash
curl http://led-controller.local/api/info
```

---

## Aggiornamento Firmware OTA

### Via pagina web (consigliato)
1. Compila il progetto in Arduino IDE: `Sketch → Export Compiled Binary`
2. Apri `http://led-controller.local` nel browser
3. Scorri fino alla sezione **Aggiornamento Firmware**
4. Seleziona il file `.bin` compilato
5. Clicca **Carica Firmware**
6. Attendi il completamento — l'ESP si riavvierà automaticamente

**Credenziali OTA web** (configurabili in `config.h`):
```
Username: admin
Password: ledcontroller
```

### Via ElegantOTA diretto
Apri `http://led-controller.local/update` per la pagina ElegantOTA nativa.

---

## Configurazione (`config.h`)

| Parametro | Default | Descrizione |
|-----------|---------|-------------|
| `FW_VERSION` | `"1.0.0"` | Versione firmware |
| `LED_PIN` | `12` | GPIO pin PWM (12 o 13) |
| `PWM_FREQ_HZ` | `1000` | Frequenza PWM in Hz |
| `PWM_RANGE` | `255` | Risoluzione PWM (0–255) |
| `PWM_DEFAULT` | `255` | Brightness default al boot |
| `WIFI_AP_NAME` | `"LED-Controller-Setup"` | Nome AP captive portal |
| `WIFI_AP_PASSWORD` | `""` | Password AP (vuoto = aperto) |
| `WIFI_PORTAL_TIMEOUT` | `180` | Timeout portale (secondi) |
| `HOSTNAME` | `"led-controller"` | Hostname mDNS |
| `OTA_WEB_USER` | `"admin"` | Username OTA web |
| `OTA_WEB_PASSWORD` | `"ledcontroller"` | Password OTA web |

---

## Indicatore LED builtin (GPIO2)

| Pattern | Significato |
|---------|-------------|
| Acceso fisso | Boot in corso |
| Lampeggio lento (1s) | Attesa configurazione WiFi |
| 3 lampeggi rapidi | Avvio completato, pronto |
| Spento | Operativo normale |
| Acceso durante upload | OTA in corso |

---

## Integrazione con altri sistemi

### Home Assistant (REST)
```yaml
light:
  - platform: template
    lights:
      led_strip:
        friendly_name: "Striscia LED"
        turn_on:
          service: rest_command.led_on
        turn_off:
          service: rest_command.led_off
        set_level:
          service: rest_command.led_brightness
          data:
            value: "{{ brightness }}"

rest_command:
  led_on:
    url: http://192.168.1.42/api/on
    method: POST
  led_off:
    url: http://192.168.1.42/api/off
    method: POST
  led_brightness:
    url: http://192.168.1.42/api/brightness
    method: POST
    content_type: application/json
    payload: '{"value": {{ value }}}'
```

### Node-RED
Usa nodi HTTP Request con metodo POST verso gli endpoint API.

---

## Troubleshooting

| Problema | Soluzione |
|----------|-----------|
| L'ESP non si connette al WiFi | Tieni premuto il pulsante reset per 10s per cancellare le credenziali e rientrare nel portale |
| `led-controller.local` non risolve | Usa l'IP diretto. mDNS può non funzionare su alcuni router Windows |
| OTA upload fallisce | Verifica che Flash size sia `4MB (FS:1MB OTA:~1019KB)` |
| LED non si accendono | Controlla il circuito: verifica Vgs del 2N7000 con multimetro |
| Heap bassa (<10KB) | Riavvia l'ESP. Evita polling molto frequente dalla UI |

---

## Struttura progetto
```
led_controller/
├── led_controller.ino   ← sketch principale
├── config.h             ← parametri configurabili
├── web_ui.h             ← interfaccia web (PROGMEM)
└── README.md            ← questo file
```
