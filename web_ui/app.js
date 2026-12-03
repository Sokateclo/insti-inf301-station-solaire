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
