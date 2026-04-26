#pragma once

// =============================================================
//  web_ui.h — HTML/CSS/JS della pagina web in PROGMEM
//  Nessuna dipendenza esterna: tutto self-contained.
// =============================================================

const char HTML_PAGE[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LED Controller</title>
<style>
  :root {
    --bg: #0f0f13;
    --card: #1a1a22;
    --border: #2a2a38;
    --accent: #f0a500;
    --accent2: #e06000;
    --text: #e8e8f0;
    --muted: #8888aa;
    --on: #4caf50;
    --off: #555568;
    --danger: #e05050;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    background: var(--bg); color: var(--text);
    font-family: 'Segoe UI', system-ui, sans-serif;
    min-height: 100vh; display: flex; flex-direction: column;
    align-items: center; padding: 24px 16px;
  }
  h1 { font-size: 1.4rem; font-weight: 600; margin-bottom: 4px; color: var(--accent); }
  .subtitle { font-size: 0.8rem; color: var(--muted); margin-bottom: 28px; }
  .card {
    background: var(--card); border: 1px solid var(--border);
    border-radius: 16px; padding: 24px; width: 100%; max-width: 380px;
    margin-bottom: 16px;
  }
  .card h2 { font-size: 0.75rem; text-transform: uppercase; letter-spacing: .08em;
    color: var(--muted); margin-bottom: 16px; }

  /* Toggle ON/OFF */
  .toggle-row { display: flex; align-items: center; justify-content: space-between; }
  .status-label { font-size: 1.1rem; font-weight: 600; }
  .toggle-btn {
    width: 64px; height: 34px; border-radius: 17px; border: none; cursor: pointer;
    transition: background .25s; position: relative; outline: none;
  }
  .toggle-btn::after {
    content: ''; position: absolute; top: 4px; left: 4px;
    width: 26px; height: 26px; border-radius: 50%; background: #fff;
    transition: transform .25s;
  }
  .toggle-btn.on  { background: var(--accent); }
  .toggle-btn.off { background: var(--off); }
  .toggle-btn.on::after  { transform: translateX(30px); }
  .toggle-btn.off::after { transform: translateX(0); }

  /* Slider */
  .slider-row { margin-top: 20px; }
  .slider-labels { display: flex; justify-content: space-between;
    font-size: 0.75rem; color: var(--muted); margin-bottom: 6px; }
  .bright-value { font-size: 1.8rem; font-weight: 700; text-align: center;
    color: var(--accent); margin-bottom: 10px; }
  input[type=range] {
    -webkit-appearance: none; width: 100%; height: 6px;
    border-radius: 3px; outline: none; cursor: pointer;
    background: linear-gradient(to right, var(--accent) 0%, var(--accent) var(--pct), var(--border) var(--pct), var(--border) 100%);
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none; width: 22px; height: 22px;
    border-radius: 50%; background: var(--accent); border: 2px solid var(--bg);
    box-shadow: 0 0 6px rgba(240,165,0,.4);
  }

  /* Quick presets */
  .presets { display: flex; gap: 8px; margin-top: 14px; flex-wrap: wrap; }
  .preset-btn {
    flex: 1; min-width: 48px; padding: 7px 4px; border-radius: 8px;
    border: 1px solid var(--border); background: transparent;
    color: var(--text); font-size: 0.8rem; cursor: pointer; transition: all .2s;
  }
  .preset-btn:hover { border-color: var(--accent); color: var(--accent); }

  /* Info grid */
  .info-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .info-item { background: var(--bg); border-radius: 10px; padding: 10px 12px; }
  .info-item .label { font-size: 0.7rem; color: var(--muted); margin-bottom: 3px; }
  .info-item .value { font-size: 0.9rem; font-weight: 600; }

  /* OTA upload */
  .ota-form { display: flex; flex-direction: column; gap: 12px; }
  .file-input-wrap { position: relative; }
  .file-input-wrap input[type=file] { position: absolute; inset: 0; opacity: 0; cursor: pointer; }
  .file-label {
    display: block; padding: 10px 14px; border-radius: 10px;
    border: 1px dashed var(--border); text-align: center;
    font-size: 0.85rem; color: var(--muted); cursor: pointer; transition: all .2s;
  }
  .file-label.selected { border-color: var(--accent); color: var(--text); }
  .upload-btn {
    padding: 11px; border-radius: 10px; border: none;
    background: var(--accent2); color: #fff; font-size: 0.9rem;
    font-weight: 600; cursor: pointer; transition: opacity .2s;
  }
  .upload-btn:disabled { opacity: .4; cursor: not-allowed; }
  .progress-wrap { display: none; }
  .progress-bar {
    height: 6px; border-radius: 3px; background: var(--border); overflow: hidden;
  }
  .progress-fill { height: 100%; background: var(--accent); width: 0; transition: width .3s; }
  .progress-label { font-size: 0.75rem; color: var(--muted); margin-top: 4px; text-align: center; }

  /* Toast */
  .toast {
    position: fixed; bottom: 24px; left: 50%; transform: translateX(-50%) translateY(80px);
    background: var(--card); border: 1px solid var(--border); border-radius: 10px;
    padding: 10px 20px; font-size: 0.85rem; transition: transform .3s;
    box-shadow: 0 4px 20px rgba(0,0,0,.4); z-index: 999;
  }
  .toast.show { transform: translateX(-50%) translateY(0); }
  .toast.ok   { border-color: var(--on); }
  .toast.err  { border-color: var(--danger); }

  .version-tag { font-size: 0.7rem; color: var(--muted); text-align: center; margin-top: 8px; }
</style>
</head>
<body>

<h1>&#127947; LED Controller</h1>
<p class="subtitle" id="hostname-label">led-controller.local</p>

<!-- Controllo principale -->
<div class="card">
  <h2>Controllo</h2>
  <div class="toggle-row">
    <span class="status-label" id="status-text">—</span>
    <button class="toggle-btn off" id="toggle-btn" onclick="toggleLed()"></button>
  </div>
  <div class="slider-row">
    <div class="bright-value"><span id="bright-pct">—</span>%</div>
    <div class="slider-labels"><span>0%</span><span>Luminosità</span><span>100%</span></div>
    <input type="range" id="brightness-slider" min="0" max="255" value="255"
      oninput="onSliderInput(this.value)" onchange="sendBrightness(this.value)">
    <div class="presets">
      <button class="preset-btn" onclick="setPreset(26)">10%</button>
      <button class="preset-btn" onclick="setPreset(64)">25%</button>
      <button class="preset-btn" onclick="setPreset(128)">50%</button>
      <button class="preset-btn" onclick="setPreset(191)">75%</button>
      <button class="preset-btn" onclick="setPreset(255)">100%</button>
    </div>
  </div>
</div>

<!-- Info sistema -->
<div class="card">
  <h2>Sistema</h2>
  <div class="info-grid">
    <div class="info-item"><div class="label">IP</div><div class="value" id="inf-ip">—</div></div>
    <div class="info-item"><div class="label">RSSI</div><div class="value" id="inf-rssi">—</div></div>
    <div class="info-item"><div class="label">Uptime</div><div class="value" id="inf-uptime">—</div></div>
    <div class="info-item"><div class="label">Heap libero</div><div class="value" id="inf-heap">—</div></div>
    <div class="info-item"><div class="label">Versione FW</div><div class="value" id="inf-fw">—</div></div>
    <div class="info-item"><div class="label">Hostname</div><div class="value" id="inf-host">—</div></div>
  </div>
</div>

<!-- OTA Upload -->
<div class="card">
  <h2>Aggiornamento Firmware (OTA)</h2>
  <div class="ota-form">
    <div class="file-input-wrap">
      <div class="file-label" id="file-label">&#128194; Seleziona file .bin</div>
      <input type="file" id="fw-file" accept=".bin" onchange="onFileSelected(this)">
    </div>
    <button class="upload-btn" id="upload-btn" disabled onclick="uploadFirmware()">
      &#8593; Carica Firmware
    </button>
    <div class="progress-wrap" id="progress-wrap">
      <div class="progress-bar"><div class="progress-fill" id="progress-fill"></div></div>
      <div class="progress-label" id="progress-label">Caricamento...</div>
    </div>
  </div>
</div>

<div class="version-tag" id="ver-tag">v—</div>

<!-- Toast notification -->
<div class="toast" id="toast"></div>

<script>
let ledOn = false;
let brightness = 255;
let pollTimer = null;

function pct(v) { return Math.round(v / 255 * 100); }

function updateSliderGradient(val) {
  const s = document.getElementById('brightness-slider');
  s.value = val;
  s.style.setProperty('--pct', pct(val) + '%');
  document.getElementById('bright-pct').textContent = pct(val);
}

function applyState(on, bright) {
  ledOn = on; brightness = bright;
  const btn = document.getElementById('toggle-btn');
  btn.className = 'toggle-btn ' + (on ? 'on' : 'off');
  document.getElementById('status-text').textContent = on ? '&#128161; Acceso' : '&#9898; Spento';
  updateSliderGradient(bright);
}

async function fetchStatus() {
  try {
    const r = await fetch('/api/status');
    if (!r.ok) return;
    const d = await r.json();
    applyState(d.on, d.brightness);
  } catch(e) {}
}

async function fetchInfo() {
  try {
    const r = await fetch('/api/info');
    if (!r.ok) return;
    const d = await r.json();
    document.getElementById('inf-ip').textContent     = d.ip || '—';
    document.getElementById('inf-rssi').textContent   = d.rssi ? d.rssi + ' dBm' : '—';
    document.getElementById('inf-uptime').textContent = formatUptime(d.uptime_s || 0);
    document.getElementById('inf-heap').textContent   = d.free_heap ? (d.free_heap/1024).toFixed(1)+' KB' : '—';
    document.getElementById('inf-fw').textContent     = d.fw_version || '—';
    document.getElementById('inf-host').textContent   = d.hostname || '—';
    document.getElementById('ver-tag').textContent    = 'FW ' + (d.fw_version || '—');
    document.getElementById('hostname-label').textContent = (d.hostname || 'led-controller') + '.local';
  } catch(e) {}
}

function formatUptime(s) {
  const h = Math.floor(s/3600), m = Math.floor((s%3600)/60), sec = s%60;
  return h > 0 ? h+'h '+m+'m' : m > 0 ? m+'m '+sec+'s' : sec+'s';
}

async function toggleLed() {
  const endpoint = ledOn ? '/api/off' : '/api/on';
  try {
    const r = await fetch(endpoint, { method: 'POST' });
    const d = await r.json();
    applyState(d.on, d.brightness);
    toast(ledOn ? 'LED accesi' : 'LED spenti', 'ok');
  } catch(e) { toast('Errore di connessione', 'err'); }
}

let sliderTimeout = null;
function onSliderInput(val) {
  updateSliderGradient(parseInt(val));
  clearTimeout(sliderTimeout);
  sliderTimeout = setTimeout(() => sendBrightness(val), 80);
}

async function sendBrightness(val) {
  val = parseInt(val);
  try {
    const r = await fetch('/api/brightness', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({ value: val })
    });
    const d = await r.json();
    applyState(d.on, d.brightness);
  } catch(e) { toast('Errore di connessione', 'err'); }
}

function setPreset(val) {
  updateSliderGradient(val);
  sendBrightness(val);
}

function onFileSelected(input) {
  const label = document.getElementById('file-label');
  const btn   = document.getElementById('upload-btn');
  if (input.files.length > 0) {
    label.textContent = '&#128194; ' + input.files[0].name;
    label.classList.add('selected');
    btn.disabled = false;
  } else {
    label.textContent = '&#128194; Seleziona file .bin';
    label.classList.remove('selected');
    btn.disabled = true;
  }
}

async function uploadFirmware() {
  const file = document.getElementById('fw-file').files[0];
  if (!file) return;
  if (!confirm('Caricare il firmware ' + file.name + '?\nIl dispositivo si riavvierà al termine.')) return;

  const wrap  = document.getElementById('progress-wrap');
  const fill  = document.getElementById('progress-fill');
  const label = document.getElementById('progress-label');
  const btn   = document.getElementById('upload-btn');

  wrap.style.display = 'block';
  btn.disabled = true;
  fill.style.width = '0%';

  const form = new FormData();
  form.append('firmware', file, file.name);

  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/update', true);

  xhr.upload.onprogress = e => {
    if (e.lengthComputable) {
      const p = Math.round(e.loaded / e.total * 100);
      fill.style.width = p + '%';
      label.textContent = 'Caricamento... ' + p + '%';
    }
  };

  xhr.onload = () => {
    if (xhr.status === 200) {
      fill.style.width = '100%';
      label.textContent = 'Completato! Riavvio in corso...';
      toast('Firmware caricato. Riavvio...', 'ok');
      setTimeout(() => location.reload(), 8000);
    } else {
      label.textContent = 'Errore: ' + xhr.status;
      toast('Upload fallito: ' + xhr.status, 'err');
      btn.disabled = false;
    }
  };
  xhr.onerror = () => {
    label.textContent = 'Errore di rete';
    toast('Errore di rete durante upload', 'err');
    btn.disabled = false;
  };

  xhr.send(form);
}

let toastTimer = null;
function toast(msg, type) {
  const el = document.getElementById('toast');
  el.textContent = msg;
  el.className = 'toast show ' + (type || '');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('show'), 3000);
}

// Polling periodico
function startPolling() {
  fetchStatus();
  fetchInfo();
  pollTimer = setInterval(() => {
    fetchStatus();
    fetchInfo();
  }, 5000);
}

window.addEventListener('load', startPolling);
// Pausa polling durante upload
document.getElementById('upload-btn').addEventListener('click', () => clearInterval(pollTimer));
</script>
</body>
</html>
)rawhtml";
