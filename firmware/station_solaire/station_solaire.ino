#include "config.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

WebServer server(80);
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
static const char INDEX_HTML[] PROGMEM = R"STATIONHTML(
<!doctype html>
<html lang="fr">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#10251e">
  <title>Supervision solaire — INSTI-Lokossa</title>
  <style>
:root {
  color-scheme: light;
  --ink: #172b24;
  --muted: #718078;
  --green: #188457;
  --green-dark: #106443;
  --line: #e5ece7;
  --surface: #fff;
  --bg: #f2f6f3;
  font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
}
* { box-sizing: border-box; }
body { margin: 0; min-width: 320px; min-height: 100vh; color: var(--ink); background: var(--bg); }
.shell { max-width: 1120px; padding: 34px 28px 22px; margin: 0 auto; }
.topbar { display: flex; align-items: center; gap: 15px; margin-bottom: 30px; }
.brand-mark { display: grid; flex: 0 0 48px; width: 48px; height: 48px; place-items: center; color: #f3c75e; background: #153c2d; border-radius: 15px; font-size: 29px; }
.heading { min-width: 0; flex: 1; }
.eyebrow { margin: 0 0 7px; color: var(--muted); font-size: 10px; font-weight: 800; letter-spacing: .13em; }
h1 { margin: 0; font-size: clamp(17px, 2vw, 22px); letter-spacing: -.035em; line-height: 1.25; }
.institution { font-weight: 550; }
.connection { display: inline-flex; align-items: center; gap: 8px; white-space: nowrap; padding: 9px 12px; border: 1px solid var(--line); border-radius: 999px; color: #69776f; background: white; font-size: 12px; font-weight: 700; }
.connection[data-connected="true"] { color: var(--green-dark); background: #eff9f3; border-color: #d5eddf; }
.connection-dot,.status-dot { width: 8px; height: 8px; border-radius: 50%; background: #aab5ae; }
.connection[data-connected="true"] .connection-dot { background: #1b9a62; box-shadow: 0 0 0 3px #d8f1e3; }
.dashboard { display: grid; grid-template-columns: 1.15fr .85fr; gap: 18px; }
.card { padding: 24px; border: 1px solid #e8eee9; border-radius: 18px; background: var(--surface); box-shadow: 0 8px 28px #1a3b2a08; }
.card h2 { margin: 0; font-size: 16px; letter-spacing: -.02em; }
.voltage-card { grid-row: span 2; min-height: 345px; }
.card-title-row { display: flex; justify-content: space-between; align-items: center; }
.sun-icon { color: #eab94b; font-size: 25px; }
.voltage-reading { display: flex; align-items: baseline; gap: 9px; margin: 36px 0 24px; font-size: clamp(65px, 9vw, 100px); font-weight: 700; letter-spacing: -.075em; line-height: 1; font-variant-numeric: tabular-nums; }
.unit { color: #718078; font-size: 25px; font-weight: 600; letter-spacing: -.02em; }
.progress-track { position: relative; height: 13px; overflow: hidden; background: #edf2ee; border-radius: 99px; }
.progress-fill { width: 0; height: 100%; border-radius: inherit; background: linear-gradient(90deg,#e9ae4d 0%,#70bc6d 48%,#168458 100%); transition: width .35s ease; }
.threshold { position: absolute; top: 0; width: 2px; height: 100%; background: #fff; opacity: .9; }
.threshold-low { left: 11.1%; }.threshold-high { left: 88.9%; }
.scale { display: flex; justify-content: space-between; margin-top: 10px; color: var(--muted); font-size: 10px; }
.demo-panel { margin-top: 31px; padding: 15px; border: 1px dashed #d7e5db; border-radius: 12px; background: #f7faf8; }
.demo-panel[hidden] { display: none; }
.demo-panel label { display: flex; justify-content: space-between; font-size: 12px; font-weight: 700; }
.demo-panel output { color: var(--green); font-variant-numeric: tabular-nums; }
.demo-panel input { display: block; width: 100%; margin: 12px 0 5px; accent-color: var(--green); }
.demo-panel p { margin: 6px 0 0; color: var(--muted); font-size: 10px; }
.status-card { min-height: 164px; }
.status-badge { display: inline-flex; align-items: center; gap: 9px; margin-top: 19px; padding: 9px 12px; color: #176b45; background: #eaf7ef; border-radius: 8px; font-size: 12px; font-weight: 800; }
.status-badge .status-dot { background: currentColor; }
.status-badge[data-status="EN CHARGE SOLAIRE"] { color: #96600c; background: #fff4db; }
.status-badge[data-status="BATTERIE FAIBLE (COUPURE)"],.status-badge[data-status="ALERTE SURTENSION"] { color: #b53d35; background: #fff0ee; }
.status-note { display: flex; align-items: flex-start; gap: 8px; margin-top: 13px; color: var(--muted); font-size: 11px; line-height: 1.5; }
.note-icon { display: grid; flex: 0 0 15px; width: 15px; height: 15px; place-items: center; color: #76857c; border: 1px solid #b8c4bc; border-radius: 50%; font: 700 10px Georgia,serif; }
.load-card { min-height: 210px; }
.load-state { display: flex; align-items: center; gap: 10px; margin: 18px 0; font-size: 21px; font-weight: 800; letter-spacing: -.03em; }
.load-indicator { width: 11px; height: 11px; border-radius: 50%; background: #acb7af; }
.load-state[data-on="true"] { color: var(--green-dark); }.load-state[data-on="true"] .load-indicator { background: #24a76b; box-shadow: 0 0 0 4px #e1f5e9; }
.load-state[data-on="false"] { color: #65736b; }
.controls { display: flex; gap: 9px; }
.button { flex: 1; min-height: 42px; padding: 10px 11px; border: 0; border-radius: 9px; cursor: pointer; font: inherit; font-size: 10px; font-weight: 800; transition: transform .15s, opacity .15s, background .15s; }
.button span { opacity: .8; white-space: nowrap; }
.button:hover:not(:disabled) { transform: translateY(-1px); }
.button:focus-visible { outline: 3px solid #8bd5ad; outline-offset: 2px; }
.button-on { color: white; background: var(--green); }.button-on:hover:not(:disabled) { background: var(--green-dark); }
.button-off { color: #536158; background: #edf1ee; }.button-off:hover:not(:disabled) { background: #e2e9e4; }
.button:disabled { cursor: not-allowed; color: #89938d; background: #e9eeea; opacity: .75; }
.warning { margin: 12px 0 0; padding: 10px 11px; color: #8e5412; background: #fff7e7; border-radius: 8px; font-size: 11px; line-height: 1.5; }
.warning[hidden] { display: none; }
.command-feedback { min-height: 14px; margin: 8px 0 0; color: var(--muted); font-size: 10px; }
footer { display: flex; justify-content: space-between; gap: 12px; margin-top: 24px; color: #89958d; font-size: 10px; }footer i { padding: 0 4px; font-style: normal; }
@media (max-width: 700px) {
  .shell { padding: 22px 16px 18px; }
  .topbar { align-items: flex-start; flex-wrap: wrap; margin-bottom: 20px; }
  .brand-mark { flex-basis: 42px; width: 42px; height: 42px; border-radius: 13px; }
  .heading { padding-top: 2px; }
  .institution { display: block; margin-top: 2px; }
  .connection { margin-left: 57px; margin-top: -4px; padding: 7px 10px; }
  .dashboard { grid-template-columns: 1fr; gap: 13px; }
  .card { padding: 20px; border-radius: 15px; }
  .voltage-card { grid-row: auto; min-height: 0; }
  .voltage-reading { margin: 27px 0 20px; }
  .status-card,.load-card { min-height: 0; }
  footer { font-size: 9px; }
}
@media (max-width: 390px) { .controls { flex-direction: column; } footer { flex-direction: column; gap: 5px; } }
@media (prefers-reduced-motion: reduce) { *,*::before,*::after { scroll-behavior: auto !important; transition-duration: .01ms !important; } }

  </style>
  <script>
(() => {
  'use strict';

  const $ = (id) => document.getElementById(id);
  const voltageEl = $('voltage');
  const fillEl = $('voltage-fill');
  const meterEl = $('voltage-meter');
  const statusBadge = $('status-badge');
  const statusText = $('status-text');
  const loadState = $('load-state');
  const loadLabel = $('load-label');
  const onButton = $('on-button');
  const offButton = $('off-button');
  const warning = $('protection-warning');
  const connection = $('connection');
  const connectionLabel = $('connection-label');
  const feedback = $('command-feedback');
  const demoPanel = $('demo-panel');
  const demoSlider = $('demo-voltage');
  const demoValue = $('demo-value');

  const POLL_INTERVAL_MS = 2500;
  const STATUS_DETAILS = {
    'NORMAL': 'Fonctionnement normal de la station.',
    'EN CHARGE SOLAIRE': 'La batterie reçoit de l’énergie solaire.',
    'BATTERIE FAIBLE (COUPURE)': 'La charge est coupée pour protéger la batterie.',
    'ALERTE SURTENSION': 'Tension supérieure à la plage habituelle. Vérifiez le système.'
  };
  let demoMode = window.location.protocol === 'file:';
  let latestState = null;

  function setConnection(connected, label) {
    connection.dataset.connected = String(connected);
    connectionLabel.textContent = label;
  }

  function deriveDemoStatus(voltage) {
    if (voltage > 15) return 'ALERTE SURTENSION';
    if (voltage < 11.5) return 'BATTERIE FAIBLE (COUPURE)';
    if (voltage >= 13.2) return 'EN CHARGE SOLAIRE';
    return 'NORMAL';
  }

  function render(data) {
    latestState = data;
    const voltage = Number(data.voltage);
    const validVoltage = Number.isFinite(voltage);
    voltageEl.textContent = validVoltage ? voltage.toFixed(2) : '--.--';
    const ratio = validVoltage ? Math.max(0, Math.min(1, (voltage - 10.5) / (15 - 10.5))) : 0;
    fillEl.style.width = `${ratio * 100}%`;
    meterEl.setAttribute('aria-valuenow', validVoltage ? voltage.toFixed(2) : '0');

    const status = String(data.status || 'NORMAL').toUpperCase();
    statusBadge.dataset.status = status;
    statusText.textContent = status;
    $('status-detail').textContent = STATUS_DETAILS[status] || 'État transmis par la station.';

    const isOn = Boolean(data.load);
    loadState.dataset.on = String(isOn);
    loadLabel.textContent = isOn ? 'EN SERVICE' : 'HORS SERVICE';

    const protectedLoad = data.protected === true;
    onButton.disabled = protectedLoad;
    warning.hidden = !protectedLoad;
  }

  function showDemo() {
    demoMode = true;
    demoPanel.hidden = false;
    setConnection(false, 'Mode démo');
    const voltage = Number(demoSlider.value);
    demoValue.value = `${voltage.toFixed(1)} V`;
    demoValue.textContent = `${voltage.toFixed(1)} V`;
    const load = latestState ? latestState.load : true;
    const protectedLoad = voltage < 11.5;
    render({ voltage, load: protectedLoad ? false : load, protected: protectedLoad, status: deriveDemoStatus(voltage) });
  }

  async function fetchStatus() {
    try {
      const response = await fetch('/api/status', { cache: 'no-store' });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      const data = await response.json();
      if (typeof data.voltage !== 'number' || typeof data.load !== 'boolean') throw new Error('Réponse API invalide');
      if (demoMode) demoMode = false;
      demoPanel.hidden = true;
      setConnection(true, 'Connecté');
      render(data);
    } catch (error) {
      showDemo();
    }
  }

  async function sendRelay(state) {
    if (state === 1 && latestState && latestState.protected === true) return;
    feedback.textContent = '';
    if (demoMode) {
      render({ ...latestState, load: Boolean(state) });
      feedback.textContent = 'Commande simulée.';
      return;
    }
    onButton.disabled = true;
    offButton.disabled = true;
    try {
      const response = await fetch(`/api/relay?state=${state}`, { cache: 'no-store' });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      feedback.textContent = 'Commande envoyée.';
      await fetchStatus();
    } catch (error) {
      feedback.textContent = 'ESP32 inaccessible — passage en mode démonstration.';
      showDemo();
    } finally {
      offButton.disabled = false;
      onButton.disabled = Boolean(latestState && latestState.protected);
    }
  }

  onButton.addEventListener('click', () => sendRelay(1));
  offButton.addEventListener('click', () => sendRelay(0));
  demoSlider.addEventListener('input', showDemo);

  if (demoMode) showDemo();
  else fetchStatus();
  window.setInterval(() => {
    if (!demoMode) fetchStatus();
  }, POLL_INTERVAL_MS);
})();

  </script>
</head>
<body>
  <main class="shell">
    <header class="topbar">
      <div class="brand-mark" aria-hidden="true"><span>☼</span></div>
      <div class="heading">
        <p class="eyebrow">UE INF301 <span>·</span> LOT 3</p>
        <h1>Station de Supervision Solaire <span class="institution">— INSTI-Lokossa (INF301)</span></h1>
      </div>
      <div class="connection" id="connection" data-connected="false" role="status" aria-live="polite">
        <span class="connection-dot"></span><span id="connection-label">Connexion…</span>
      </div>
    </header>

    <section class="dashboard" aria-label="État de la station solaire">
      <article class="card voltage-card">
        <div class="card-title-row">
          <div><p class="eyebrow">MESURE EN TEMPS RÉEL</p><h2>Tension batterie</h2></div>
          <span class="sun-icon" aria-hidden="true">☀</span>
        </div>
        <div class="voltage-reading"><span id="voltage">--.--</span><span class="unit">V</span></div>
        <div class="progress-track" role="meter" aria-label="Niveau de tension batterie" aria-valuemin="10.5" aria-valuemax="15" aria-valuenow="0" id="voltage-meter">
          <div class="progress-fill" id="voltage-fill"></div>
          <span class="threshold threshold-low"></span><span class="threshold threshold-high"></span>
        </div>
        <div class="scale"><span>10,5 V · seuil bas</span><span>15,0 V · seuil haut</span></div>
        <div id="demo-panel" class="demo-panel" hidden>
          <label for="demo-voltage">Simuler la tension <output id="demo-value">12,5 V</output></label>
          <input id="demo-voltage" type="range" min="10" max="16" step="0.1" value="12.5">
          <p>Mode démonstration local — les commandes sont simulées.</p>
        </div>
      </article>

      <article class="card status-card">
        <p class="eyebrow">ÉTAT DU SYSTÈME</p>
        <h2>Diagnostic</h2>
        <div id="status-badge" class="status-badge" data-status="NORMAL" aria-live="polite"><span class="status-dot"></span><span id="status-text">En attente des données</span></div>
        <div class="status-note"><span class="note-icon" aria-hidden="true">i</span><span id="status-detail">Les données de la station apparaîtront ici.</span></div>
      </article>

      <article class="card load-card">
        <p class="eyebrow">SORTIE RELAIS</p>
        <h2>État de la charge</h2>
        <div class="load-state" id="load-state" data-on="false" aria-live="polite">
          <span class="load-indicator" aria-hidden="true"></span><span id="load-label">--</span>
        </div>
        <div class="controls">
          <button id="on-button" class="button button-on" type="button">ACTIVER LA CHARGE <span>(ON)</span></button>
          <button id="off-button" class="button button-off" type="button">COUPER LA CHARGE <span>(OFF)</span></button>
        </div>
        <p id="protection-warning" class="warning" role="alert" hidden><span aria-hidden="true">⚠</span> Délestage batterie faible actif sous 11,5 V. L’activation de la charge est verrouillée.</p>
        <p id="command-feedback" class="command-feedback" aria-live="polite"></p>
      </article>
    </section>

    <footer><span>Supervision locale · Station Solaire ESP32</span><span>INSTI-Lokossa <i>•</i> INF301</span></footer>
  </main>
</body>
</html>

)STATIONHTML";

constexpr size_t SAMPLE_COUNT = 30;
uint32_t sampleMv[SAMPLE_COUNT] = {};
size_t sampleIndex = 0, sampleSize = 0;
float batteryVoltage = 0.0f;
bool relayOn = false;
bool lowVoltageLock = false;
uint32_t lastLcdUpdate = 0, lastSerialUpdate = 0;

void setRelay(bool on) {
  relayOn = on;
  const uint8_t active = RELAY_ACTIVE_LOW ? LOW : HIGH;
  digitalWrite(PIN_RELAIS, on ? active : (active == LOW ? HIGH : LOW));
}

void updateVoltage() {
  sampleMv[sampleIndex] = analogReadMilliVolts(PIN_ADC_BAT);
  sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;
  if (sampleSize < SAMPLE_COUNT) ++sampleSize;
  uint64_t total = 0;
  for (size_t i = 0; i < sampleSize; ++i) total += sampleMv[i];
  const float v_adc = static_cast<float>(total) / sampleSize;
  batteryVoltage = (v_adc / 1000.0f) * ((R1 + R2) / R2) * CALIB_FACTOR;

  if (batteryVoltage <= V_SEUIL_BAS) {
    lowVoltageLock = true;
    setRelay(false); // Coupure appliquée dès que la mesure atteint le seuil bas.
  } else if (lowVoltageLock && batteryVoltage >= V_SEUIL_REPRISE) {
    lowVoltageLock = false;
  }
}

const char* systemStatus() {
  if (batteryVoltage > V_SEUIL_HAUT) return "ALERTE SURTENSION";
  if (lowVoltageLock) return "BATTERIE FAIBLE (COUPURE)";
  if (batteryVoltage >= V_SEUIL_CHARGE) return "EN CHARGE SOLAIRE";
  return "NORMAL";
}

void handleStatus() {
  char json[192];
  snprintf(json, sizeof(json), "{\"voltage\":%.2f,\"load\":%s,\"protected\":%s,\"status\":\"%s\"}",
           batteryVoltage, relayOn ? "true" : "false",
           (lowVoltageLock || batteryVoltage < V_SEUIL_REPRISE) ? "true" : "false", systemStatus());
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleRelay() {
  if (!server.hasArg("state") || (server.arg("state") != "0" && server.arg("state") != "1")) {
    server.send(400, "application/json", "{\"error\":\"state doit valoir 0 ou 1\"}");
    return;
  }
  const bool requested = server.arg("state") == "1";
  if (requested && (lowVoltageLock || batteryVoltage < V_SEUIL_REPRISE)) {
    lowVoltageLock = true;
    setRelay(false);
    server.send(423, "application/json", "{\"error\":\"protection batterie\"}");
    return;
  }
  setRelay(requested);
  server.send(200, "application/json", requested ? "{\"load\":true}" : "{\"load\":false}");
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void updateLcd() {
  char line0[17], line1[17];
  snprintf(line0, sizeof(line0), "Batterie: %5.2fV", batteryVoltage);
  const char* status = systemStatus();
  if (lowVoltageLock) snprintf(line1, sizeof(line1), "PROTECTION BASSE");
  else if (batteryVoltage > V_SEUIL_HAUT) snprintf(line1, sizeof(line1), "ALERTE SURTENSION");
  else if (batteryVoltage >= V_SEUIL_CHARGE) snprintf(line1, sizeof(line1), "EN CHARGE SOLAIRE");
  else snprintf(line1, sizeof(line1), "Charge: %s", relayOn ? "ACTIVE" : "COUPEE");
  (void)status;
  lcd.setCursor(0, 0); lcd.print("                ");
  lcd.setCursor(0, 0); lcd.print(line0);
  lcd.setCursor(0, 1); lcd.print("                ");
  lcd.setCursor(0, 1); lcd.print(line1);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAIS, OUTPUT);
  setRelay(false);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_ADC_BAT, ADC_11db);
  Wire.begin(I2C_SDA, I2C_SCL);
  lcd.init(); lcd.backlight();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.begin(STA_SSID, STA_PASS);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/relay", HTTP_GET, handleRelay);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
  Serial.println("Station solaire démarrée (115200 bauds)");
  Serial.print("IP AP: "); Serial.println(WiFi.softAPIP());
  Serial.print("Connexion STA à: "); Serial.println(STA_SSID);
}

void loop() {
  updateVoltage();
  server.handleClient();
  const uint32_t now = millis();
  if (now - lastLcdUpdate >= 1000) { lastLcdUpdate = now; updateLcd(); }
  if (now - lastSerialUpdate >= 1000) {
    lastSerialUpdate = now;
    Serial.printf("Batterie: %.2f V | relais: %s | statut: %s | IP AP: %s | IP STA: %s\n",
      batteryVoltage, relayOn ? "ON" : "OFF", systemStatus(), WiFi.softAPIP().toString().c_str(),
      WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "non connectée");
  }
  delay(10);
}
