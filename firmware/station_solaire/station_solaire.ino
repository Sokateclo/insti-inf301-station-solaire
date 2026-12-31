#include "config.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

OneWire oneWire(PIN_DS18B20);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);

constexpr size_t SAMPLE_COUNT = 20;
uint32_t sampleMv[SAMPLE_COUNT] = {};
size_t sampleIndex = 0;
size_t sampleSize = 0;

float batteryVoltage = 0.0f;
float temperatureC = 25.0f;
bool relayOn = false;
bool lowVoltageLock = false;
bool serverConnected = false;

uint32_t lastSampleMs = 0;
uint32_t lastTempMs = 0;
uint32_t lastSendMs = 0;
uint32_t lastLcdMs = 0;
uint32_t lastWifiCheckMs = 0;

void setRelay(bool on) {
  relayOn = on;
  const uint8_t activeLevel = RELAY_ACTIVE_LOW ? LOW : HIGH;
  digitalWrite(PIN_RELAIS, on ? activeLevel : (activeLevel == LOW ? HIGH : LOW));
}

void updateTemperature() {
  sensors.requestTemperatures();
  const float t = sensors.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C || t < -40.0f || t > 125.0f) {
    temperatureC = 25.0f;
  } else {
    temperatureC = t;
  }
}

void updateSensors() {
  sampleMv[sampleIndex] = analogReadMilliVolts(PIN_ADC_BAT);
  sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;
  if (sampleSize < SAMPLE_COUNT) ++sampleSize;

  uint64_t total = 0;
  for (size_t i = 0; i < sampleSize; ++i) total += sampleMv[i];

  const float vAdc = static_cast<float>(total) / sampleSize;
  batteryVoltage = (vAdc / 1000.0f) * ((R1 + R2) / R2) * CALIB_FACTOR;

  // Protection autonome immediate (fonctionne meme sans Wi-Fi)
  if (batteryVoltage <= V_SEUIL_BAS) {
    lowVoltageLock = true;
    setRelay(false);
  } else if (lowVoltageLock && batteryVoltage >= V_SEUIL_REPRISE) {
    lowVoltageLock = false;
  }
}

const char* systemStatus() {
  if (batteryVoltage > V_SEUIL_HAUT) return "ALERTE SURTENSION";
  if (lowVoltageLock) return "PROTECTION BASSE";
  if (batteryVoltage >= V_SEUIL_CHARGE) return "EN CHARGE SOLAIRE";
  return relayOn ? "Charge: ACTIVE" : "Charge: COUPEE";
}

void ensureWifiConnected() {
  if (WiFi.status() == WL_CONNECTED) return;
  serverConnected = false;
  Serial.println("[WiFi] Reconnexion en cours...");
  WiFi.disconnect();
  WiFi.begin(STA_SSID, STA_PASS);
}

void syncWithBackend() {
  if (WiFi.status() != WL_CONNECTED) {
    serverConnected = false;
    return;
  }

  HTTPClient http;
  http.setReuse(false);            // Evite de bloquer le serveur apres plusieurs minutes
  http.setTimeout(HTTP_TIMEOUT_MS);

  String url = String(SERVER_URL);
  WiFiClientSecure secureClient;
  bool started = false;
  if (url.startsWith("https://")) {
    secureClient.setInsecure();
    started = http.begin(secureClient, url);
  } else {
    started = http.begin(url);
  }

  if (!started) {
    serverConnected = false;
    return;
  }

  http.addHeader("Content-Type", "application/json");
  if (strlen(API_KEY) > 0) {
    http.addHeader("X-API-Key", API_KEY);
  }

  char payload[160];
  snprintf(
    payload,
    sizeof(payload),
    "{\"tension\":%.2f,\"temperature\":%.1f,\"relais_actif\":%s,\"verrouille\":%s}",
    batteryVoltage,
    temperatureC,
    relayOn ? "true" : "false",
    lowVoltageLock ? "true" : "false"
  );

  int httpCode = http.POST(reinterpret_cast<uint8_t*>(payload), strlen(payload));

  if (httpCode == 200) {
    serverConnected = true;
    String resp = http.getString();

    // Extraction legere de "commande_relais":true/false sans fragmentation memoire
    bool cmdRelais = (resp.indexOf("\"commande_relais\":true") != -1) ||
                     (resp.indexOf("\"commande_relais\": true") != -1);

    if (lowVoltageLock || batteryVoltage <= V_SEUIL_BAS) {
      setRelay(false);
    } else {
      setRelay(cmdRelais);
    }
  } else {
    serverConnected = false;
    Serial.printf("[HTTP] Erreur POST /api/mesures : code %d\n", httpCode);
  }

  http.end();
}

void updateLcd() {
  char line0[17], line1[17];
  snprintf(line0, sizeof(line0), "Bat:%5.2fV %s", batteryVoltage, serverConnected ? "ON " : "OFF");
  snprintf(line1, sizeof(line1), "%-16s", systemStatus());

  lcd.setCursor(0, 0);
  lcd.print(line0);
  lcd.setCursor(0, 1);
  lcd.print(line1);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAIS, OUTPUT);
  setRelay(false);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_ADC_BAT, ADC_11db);

  sensors.begin();
  updateTemperature();

  Wire.begin(I2C_SDA, I2C_SCL);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Station Solaire");
  lcd.setCursor(0, 1);
  lcd.print("Connexion WiFi..");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(STA_SSID, STA_PASS);

  Serial.print("Connexion au WiFi : ");
  Serial.println(STA_SSID);
}

void loop() {
  const uint32_t now = millis();

  // 1. Lecture tension et securite batterie toutes les 50 ms
  if (now - lastSampleMs >= 50) {
    lastSampleMs = now;
    updateSensors();
  }

  // 2. Lecture temperature DS18B20 toutes les 1000 ms
  if (now - lastTempMs >= 1000) {
    lastTempMs = now;
    updateTemperature();
  }

  // 3. Verification Wi-Fi toutes les 5 s si deconnecte
  if (now - lastWifiCheckMs >= 5000) {
    lastWifiCheckMs = now;
    ensureWifiConnected();
  }

  // 4. Synchronisation avec Python selon SEND_INTERVAL_MS
  if (now - lastSendMs >= SEND_INTERVAL_MS) {
    lastSendMs = now;
    syncWithBackend();
    Serial.printf("Bat: %.2f V | Temp: %.1f C | Relais: %s | Serveur: %s | IP: %s\n",
      batteryVoltage,
      temperatureC,
      relayOn ? "ON" : "OFF",
      serverConnected ? "OK" : "HS",
      WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "0.0.0.0"
    );
  }

  // 5. Rafraichissement ecran LCD toutes les 500 ms
  if (now - lastLcdMs >= 500) {
    lastLcdMs = now;
    updateLcd();
  }
}
