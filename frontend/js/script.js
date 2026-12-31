const API = (typeof window.STATION_API_BASE === "string" && window.STATION_API_BASE.trim())
  ? window.STATION_API_BASE.trim().replace(/\/+$/, "")
  : (window.location.protocol === "file:" ? "http://localhost:8000" : window.location.origin);
const state = {
  online: false,
  voltage: null,
  percent: 0,
  temperature: null,
  relay: false,
  charging: false,
  locked: false,
  timestamp: null,
  busy: false,
  lastOkAt: 0
};

const $ = (id) => document.getElementById(id);

const csvButton = $("csvButton");
if (csvButton) {
  csvButton.href = API + "/api/export.csv";
}

const chart = new Chart($("historyChart"), {
  type: "line",
  data: {
    labels: [],
    datasets: [
      {
        label: "Tension (V)",
        data: [],
        borderColor: "#0284c7",
        backgroundColor: "transparent",
        borderWidth: 2,
        pointRadius: 2,
        tension: 0.35,
        yAxisID: "v"
      },
      {
        label: "Température (°C)",
        data: [],
        borderColor: "#f59e0b",
        backgroundColor: "transparent",
        borderWidth: 2,
        pointRadius: 2,
        tension: 0.35,
        yAxisID: "t"
      }
    ]
  },
  options: {
    responsive: true,
    maintainAspectRatio: false,
    interaction: { mode: "index", intersect: false },
    plugins: { legend: { display: false } },
    scales: {
      v: {
        position: "left",
        title: { display: true, text: "Tension (V)" },
        min: 10,
        max: 15
      },
      t: {
        position: "right",
        title: { display: true, text: "Température (°C)" },
        grid: { drawOnChartArea: false }
      },
      x: { ticks: { maxTicksLimit: 8 } }
    }
  }
});

function formatNumber(value, decimals) {
  return value.toFixed(decimals).replace(".", ",");
}

function setBadge(el, text, kind) {
  el.textContent = text;
  el.className = "status-badge " + kind;
}

function elapsedLabel(isoTimestamp) {
  if (!isoTimestamp) return "Dernière mesure indisponible.";
  const parsed = Date.parse(isoTimestamp);
  if (!Number.isFinite(parsed)) return "Dernière mesure indisponible.";
  const seconds = Math.max(0, Math.round((Date.now() - parsed) / 1000));
  return "Dernière mesure reçue il y a " + seconds + " s.";
}

function render() {
  const off = !state.online;
  const hasVoltage = Number.isFinite(state.voltage);
  const hasTemp = Number.isFinite(state.temperature);
  const low = !off && (state.locked || (hasVoltage && state.voltage <= 11.5));
  const charging = !off && !low && (state.charging || (hasVoltage && state.voltage >= 13.2));

  const connectionBadge = $("connectionStatus");
  connectionBadge.className = "status-badge " + (off ? "offline" : "online");
  $("connectionLabel").textContent = off ? "Hors ligne" : "ESP32 connecté";

  const alerts = $("alertStack");
  alerts.replaceChildren();
  if (off) {
    const banner = document.createElement("div");
    banner.className = "alert-banner offline-alert";
    banner.textContent = "Station hors ligne. " + elapsedLabel(state.timestamp);
    alerts.append(banner);
  } else if (low) {
    const banner = document.createElement("div");
    banner.className = "alert-banner low-voltage";
    const vText = hasVoltage ? formatNumber(state.voltage, 2) + " V" : "-- V";
    banner.textContent = "Batterie critique : " + vText + ". La charge est coupée sous 11,50 V.";
    alerts.append(banner);
  }

  $("voltage").textContent = off || !hasVoltage ? "--" : formatNumber(state.voltage, 2);
  $("temperature").textContent = off || !hasTemp ? "--" : formatNumber(state.temperature, 1);

  const bar = $("batteryProgress");
  bar.style.width = off ? "0%" : state.percent + "%";
  bar.style.background = low ? "var(--red)" : charging ? "var(--blue)" : "var(--green)";
  $("batteryPercent").textContent = off ? "--" : state.percent + " %";

  const footer = $("voltageFooter");
  footer.className = "card-footer " + (off ? "is-offline" : low ? "is-critical" : charging ? "is-charging" : "");
  $("voltageMessage").textContent = off
    ? "Mesure indisponible."
    : low
      ? "Batterie protégée. Charge coupée."
      : charging
        ? "La batterie se recharge au soleil (13,2 à 15,0 V)."
        : "Tension normale";

  setBadge(
    $("batteryStatus"),
    off ? "Hors ligne" : low ? "CRITIQUE" : charging ? "CHARGE SOLAIRE" : "NORMAL",
    off ? "offline" : low ? "danger-badge" : charging ? "charging-badge" : "normal"
  );

  $("thermalMessage").textContent = off || !hasTemp ? "Température indisponible." : "Température normale.";
  setBadge(
    $("temperatureStatus"),
    off || !hasTemp ? "INDISPONIBLE" : "NORMAL",
    off || !hasTemp ? "offline" : "normal"
  );

  setBadge(
    $("lampStatus"),
    !off && state.relay ? "Lampe allumée" : "Lampe éteinte",
    !off && state.relay ? "normal" : "neutral"
  );

  const button = $("lampButton");
  const icon = $("lampButtonIcon");
  const buttonText = $("lampButtonText");
  const disabled = off || low || state.busy;
  button.disabled = disabled;

  if (off) {
    button.className = "command-button turn-on";
    icon.className = "bi bi-wifi-off";
    buttonText.textContent = "Commande indisponible (ESP32 déconnecté).";
  } else if (low) {
    button.className = "command-button turn-on";
    icon.className = "bi bi-lock-fill";
    buttonText.textContent = "Allumage indisponible. Rechargez la batterie à 12,40 V.";
  } else if (state.busy) {
    button.className = "command-button " + (state.relay ? "turn-off" : "turn-on");
    icon.className = "bi bi-arrow-repeat";
    buttonText.textContent = "Envoi de l'ordre à l'ESP32...";
  } else if (state.relay) {
    button.className = "command-button turn-off";
    icon.className = "bi bi-power";
    buttonText.textContent = "Éteindre la lampe";
  } else {
    button.className = "command-button turn-on";
    icon.className = "bi bi-power";
    buttonText.textContent = "Allumer la lampe";
  }

  const safetyNote = $("safetyNote");
  const safetyCaption = $("safetyCaption");
  if (low) {
    safetyNote.className = "safety-strip warning-strip";
    safetyNote.textContent = "À 12,40 V, vous pourrez rallumer la lampe manuellement.";
    safetyCaption.className = "safety-caption is-hidden";
  } else if (off || charging) {
    safetyNote.className = "safety-strip is-hidden";
    safetyCaption.className = "safety-caption is-hidden";
  } else {
    safetyNote.className = "safety-strip normal-strip";
    safetyNote.textContent = "La protection de l'ESP32 reste prioritaire. Les commandes restent manuelles.";
    safetyCaption.className = "safety-caption";
    safetyCaption.textContent = "Après une coupure, rallumez la lampe manuellement. Seuil de coupure : 11,50 V.";
  }
}

async function refresh() {
  try {
    const response = await fetch(API + "/api/etat", { cache: "no-store" });
    if (!response.ok) throw new Error(String(response.status));
    const data = await response.json();

    state.online = data.esp32_en_ligne === true;
    state.voltage = Number.isFinite(Number(data.tension)) ? Number(data.tension) : null;
    state.percent = Number.isFinite(Number(data.pourcentage)) ? Number(data.pourcentage) : 0;
    state.temperature = Number.isFinite(Number(data.temperature)) ? Number(data.temperature) : null;
    state.relay = data.relais_actif === true;
    state.charging = data.charge_solaire === true;
    state.locked = data.verrouille === true || data.delestage_verrouille === true;
    state.timestamp = typeof data.timestamp === "string" ? data.timestamp : null;
    state.lastOkAt = Date.now();
  } catch (err) {
    if (!state.lastOkAt || Date.now() - state.lastOkAt > 9000) {
      state.online = false;
    }
  }

  try {
    const response = await fetch(API + "/api/historique", { cache: "no-store" });
    if (response.ok) {
      const rows = await response.json();
      chart.data.labels = rows.map((row) => (row.timestamp || "").slice(11, 19));
      chart.data.datasets[0].data = rows.map((row) =>
        Number.isFinite(Number(row.tension)) ? Number(row.tension) : null
      );
      chart.data.datasets[1].data = rows.map((row) =>
        Number.isFinite(Number(row.temperature)) ? Number(row.temperature) : null
      );
      chart.update("none");
    }
  } catch (err) {}

  render();
}

$("lampButton").addEventListener("click", async () => {
  if ($("lampButton").disabled) return;
  const desired = !state.relay;
  const message = $("commandMessage");
  message.textContent = "";
  state.busy = true;
  render();

  try {
    const response = await fetch(API + "/api/commande", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ relais_actif: desired })
    });
    const body = await response.json().catch(() => ({}));
    if (!response.ok) {
      message.textContent = body.message || "Commande refusée (" + response.status + ").";
    } else {
      state.relay = body.relais_actif === undefined ? desired : body.relais_actif === true;
    }
  } catch (err) {
    message.textContent = "Station hors ligne : commande non envoyée.";
  } finally {
    state.busy = false;
    await refresh();
  }
});

render();
refresh();
setInterval(refresh, 1000);
