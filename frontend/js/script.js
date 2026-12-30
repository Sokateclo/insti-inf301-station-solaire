const API = "http://localhost:8000";
const state = { online: false, voltage: 12.64, percent: 78, temperature: 31.2, relay: true, charging: false, locked: false, last: 0 };
const $ = (id) => document.getElementById(id);

const chart = new Chart($("historyChart"), {
  type: "line",
  data: {
    labels: [],
    datasets: [
      { label: "Tension (V)", data: [], borderColor: "#0284c7", backgroundColor: "transparent", borderWidth: 2, pointRadius: 2, tension: 0.35, yAxisID: "v" },
      { label: "Température (°C)", data: [], borderColor: "#f59e0b", backgroundColor: "transparent", borderWidth: 2, pointRadius: 2, tension: 0.35, yAxisID: "t" }
    ]
  },
  options: {
    responsive: true, maintainAspectRatio: false, interaction: { mode: "index", intersect: false },
    plugins: { legend: { display: false } },
    scales: {
      v: { position: "left", title: { display: true, text: "Tension (V)" }, min: 10, max: 15 },
      t: { position: "right", title: { display: true, text: "Température (°C)" }, grid: { drawOnChartArea: false } },
      x: { ticks: { maxTicksLimit: 8 } }
    }
  }
});

const first = (o, ks) => { for (const k of ks) if (o?.[k] != null) return o[k]; };
const num = (o, ks, d) => { for (const k of ks) { const n = Number(o?.[k]); if (Number.isFinite(n)) return n; } return d; };
const yes = (v) => v === true || v === 1 || ["true", "on", "ON", "actif"].includes(v);
function badge(el, text, kind) { el.textContent = text; el.className = "status-badge " + kind; }

function render() {
  const off = !state.online;
  const low = !off && (state.locked || state.voltage <= 11.5);
  const charging = !off && !low && (state.charging || state.voltage >= 13.2);

  const c = $("connectionStatus");
  c.className = "status-badge " + (off ? "offline" : "online");
  c.innerHTML = '<span class="status-dot"></span>ESP32 ' + (off ? "Hors ligne" : "En ligne");
  c.querySelector(".status-dot").style.background = off ? "#94a3b8" : "var(--green)";

  const alerts = $("alertStack");
  alerts.replaceChildren();
  if (off || low) {
    const b = document.createElement("div");
    b.className = "alert-banner " + (off ? "offline-alert" : "low-voltage");
    b.textContent = off ? "Station ESP32 hors ligne — Dernière mesure indisponible" : "Délestage actif : batterie critique (≤ 11,50 V). Charge coupée.";
    alerts.append(b);
  }

  $("voltage").textContent = off ? "— —" : state.voltage.toFixed(2).replace(".", ",");
  $("temperature").textContent = off ? "—" : state.temperature.toFixed(1).replace(".", ",");

  const bar = $("batteryProgress");
  bar.style.width = off ? "0%" : state.percent + "%";
  bar.style.background = low ? "var(--red)" : charging ? "var(--blue)" : "var(--green)";
  $("batteryPercent").textContent = off ? "—" : state.percent + " %";
  $("voltageMessage").textContent = off ? "Aucune mesure reçue" : low ? "Batterie critique — coupure auto" : charging ? "Charge solaire active (13,2–15,0 V)" : "Tension nominale (OK)";
  badge($("batteryStatus"), off ? "HORS LIGNE" : low ? "DÉLESTAGE" : charging ? "CHARGE SOLAIRE" : "NORMAL", off ? "offline" : low ? "danger-badge" : charging ? "charging-badge" : "normal");

  $("thermalMessage").textContent = off ? "État thermique : indisponible" : "État thermique : Normal";
  badge($("temperatureStatus"), off ? "—" : "NORMAL", off ? "offline" : "normal");

  badge($("lampStatus"), off ? "Relais indisponible" : state.relay ? "Lampe ALLUMÉE (ON)" : "Lampe ÉTEINTE (OFF)", off ? "offline" : state.relay ? "normal" : "neutral");
  const btn = $("lampButton");
  const locked = state.locked || low || off;
  btn.disabled = locked;
  btn.className = "command-button " + (state.relay ? "turn-off" : "turn-on");
  btn.textContent = locked ? "🔒 Délestage verrouillé" : state.relay ? "Éteindre la lampe (OFF)" : "Allumer la lampe (ON)";
}

async function refresh() {
  try {
    const r = await fetch(API + "/api/etat", { cache: "no-store" });
    if (!r.ok) throw Error(r.status);
    const d = await r.json();
    state.online = yes(first(d, ["esp32_en_ligne", "en_ligne", "online"]));
    state.voltage = num(d, ["tension", "voltage"], state.voltage);
    state.percent = num(d, ["pourcentage", "percent"], Math.max(0, Math.min(100, Math.round(((state.voltage - 11.5) / 1.3) * 100))));
    state.temperature = num(d, ["temperature", "temp"], state.temperature);
    state.relay = yes(first(d, ["relais_actif", "relay_active"]));
    state.charging = yes(first(d, ["charge_solaire", "charging"]));
    state.locked = yes(first(d, ["delestage_verrouille", "verrouille", "locked"]));
    state.last = Date.now();
  } catch (e) {
    if (!state.last || Date.now() - state.last > 9000) state.online = false;
  }
  try {
    const r = await fetch(API + "/api/historique", { cache: "no-store" });
    if (r.ok) {
      const rows = await r.json();
      chart.data.labels = rows.map((x) => (x.timestamp || "").slice(11, 19));
      chart.data.datasets[0].data = rows.map((x) => num(x, ["tension"], null));
      chart.data.datasets[1].data = rows.map((x) => num(x, ["temperature"], null));
      chart.update("none");
    }
  } catch (e) {}
  render();
}

$("lampButton").addEventListener("click", async () => {
  if ($("lampButton").disabled) return;
  const desired = !state.relay;
  const msg = $("commandMessage");
  msg.textContent = "";
  $("lampButton").disabled = true;
  try {
    const r = await fetch(API + "/api/commande", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ relais_actif: desired })
    });
    const b = await r.json().catch(() => ({}));
    if (!r.ok) msg.textContent = b.message || "Commande refusée (" + r.status + ").";
    else state.relay = b.relais_actif === undefined ? desired : yes(b.relais_actif);
  } catch (e) {
    msg.textContent = "Station hors ligne : commande non envoyée.";
  }
  await refresh();
});

render();
refresh();
setInterval(refresh, 3000);
