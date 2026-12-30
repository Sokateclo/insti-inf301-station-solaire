#include <WiFi.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// 1 = Simulation Wokwi | 0 = Montage matériel réel
#define MODE_SIMULATION 1

#if MODE_SIMULATION
  const char* WIFI_SSID  = "Wokwi-GUEST";
  const char* WIFI_PASS  = "";
  // VS Code Wokwi : "http://host.wokwi.internal:8000/api/mesures"
  // Wokwi Web     : remplace par ton URL localhost.run + "/api/mesures"
  const char* SERVER_URL = "http://host.wokwi.internal:8000/api/mesures";
#else
  const char* WIFI_SSID  = "Nom_WiFi_Terrain";
  const char* WIFI_PASS  = "MotDePasseWiFi";
  const char* SERVER_URL = "http://192.168.1.50:8000/api/mesures";
#endif

// Pont diviseur : R1 = 40 kOhm (4x10k serie), R2 = 10 kOhm -> facteur exact = 5.0
const int PIN_BATTERIE = 34;
const int PIN_DS18B20  = 4;
const int PIN_RELAIS   = 26;

const float SEUIL_COUPURE_V        = 11.50;
const float SEUIL_DEVERROUILLAGE_V = 12.40;
const unsigned long INTERVALLE_MS  = 5000;

OneWire oneWire(PIN_DS18B20);
DallasTemperature sensors(&oneWire);

bool relaisActif = false;
bool delestageVerrouille = false;
unsigned long dernierEnvoi = 0;

float lireTensionBatterie() {
  long somme = 0;
  for (int i = 0; i < 10; i++) {
    somme += analogRead(PIN_BATTERIE);
    delay(2);
  }
  float brutMoyen = somme / 10.0;
  float vBroche = (brutMoyen / 4095.0) * 3.3;
  return vBroche * 5.0;
}

float lireTemperature() {
  sensors.requestTemperatures();
  float t = sensors.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C || t < -40.0 || t > 125.0) {
    return 28.0;
  }
  return t;
}

void appliquerSecurite(float tension) {
  if (tension <= SEUIL_COUPURE_V) {
    if (!delestageVerrouille || relaisActif) {
      Serial.println("[SECURITE] Tension <= 11.50V -> Coupure immediate et verrouillage !");
    }
    relaisActif = false;
    delestageVerrouille = true;
    digitalWrite(PIN_RELAIS, LOW);
  } else if (delestageVerrouille && tension >= SEUIL_DEVERROUILLAGE_V) {
    delestageVerrouille = false;
    Serial.println("[SECURITE] Seuil 12.40V atteint -> Deverrouille (attente ordre manuel Web).");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAIS, OUTPUT);
  digitalWrite(PIN_RELAIS, LOW);
  sensors.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connexion Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connecte !");
}

void loop() {
  float tension = lireTensionBatterie();
  float temperature = lireTemperature();

  appliquerSecurite(tension);

  if (millis() - dernierEnvoi >= INTERVALLE_MS) {
    dernierEnvoi = millis();

    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(SERVER_URL);
      http.addHeader("Content-Type", "application/json");

      char payload[160];
      snprintf(payload, sizeof(payload),
               "{\"tension\":%.2f,\"temperature\":%.1f,\"relais_actif\":%s,\"verrouille\":%s}",
               tension, temperature,
               relaisActif ? "true" : "false",
               delestageVerrouille ? "true" : "false");

      int code = http.POST(payload);
      if (code == 200) {
        String reponse = http.getString();
        bool ordreWeb = (reponse.indexOf("\"commande_relais\":true") != -1);

        if (!delestageVerrouille && tension > SEUIL_COUPURE_V) {
          relaisActif = ordreWeb;
          digitalWrite(PIN_RELAIS, relaisActif ? HIGH : LOW);
        }
        Serial.printf("U=%.2fV | T=%.1fC | Relais=%s | Verrou=%s\n",
                      tension, temperature,
                      relaisActif ? "ON" : "OFF",
                      delestageVerrouille ? "OUI" : "NON");
      } else {
        Serial.printf("Erreur HTTP POST : %d\n", code);
      }
      http.end();
    }
  }
  delay(100);
}
