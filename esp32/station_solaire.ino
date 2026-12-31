#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// 1 = Simulation Wokwi | 0 = Montage materiel reel
#define MODE_SIMULATION 1

#if MODE_SIMULATION
  const char* WIFI_SSID  = "Wokwi-GUEST";
  const char* WIFI_PASS  = "";
  // Remplacer par l'URL exacte du service Render apres creation :
  const char* SERVER_URL = "https://insti-inf301-station-solaire.onrender.com/api/mesures";
#else
  const char* WIFI_SSID  = "Nom_WiFi_Terrain";
  const char* WIFI_PASS  = "MotDePasseWiFi";
  // Remplacer par l'URL exacte du service Render apres creation :
  const char* SERVER_URL = "https://insti-inf301-station-solaire.onrender.com/api/mesures";
#endif

// Brochage ESP32 (aligne sur simulation_wokwi/diagram.json et le schema materiel)
const int PIN_BATTERIE = 34;
const int PIN_DS18B20  = 4;
const int PIN_RELAIS   = 26;
const int PIN_I2C_SDA  = 21;
const int PIN_I2C_SCL  = 22;

const uint8_t LCD_ADDR = 0x27;
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROWS = 2;

// Pont diviseur : R1 = 40 kOhm (4x10k serie), R2 = 10 kOhm -> facteur exact = 5.0
// (Wokwi : potentiometre 0-3.3 V simule 0-16.5 V batterie)
const float FACTEUR_DIVISEUR       = 5.0;
const float SEUIL_COUPURE_V        = 11.50;
const float SEUIL_DEVERROUILLAGE_V = 12.40;
const float SEUIL_CHARGE_V         = 13.20;
const unsigned long INTERVALLE_MS  = 5000;

OneWire oneWire(PIN_DS18B20);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

bool relaisActif = false;
bool delestageVerrouille = false;
unsigned long dernierEnvoi = 0;
unsigned long dernierLcd = 0;

float lireTensionBatterie() {
  long somme = 0;
  for (int i = 0; i < 10; i++) {
    somme += analogRead(PIN_BATTERIE);
    delay(2);
  }
  float brutMoyen = somme / 10.0;
  float vBroche = (brutMoyen / 4095.0) * 3.3;
  return vBroche * FACTEUR_DIVISEUR;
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
      Serial.println("[SECURITE] Tension <= 11.50V -> Coupure immediate et verrouillage.");
    }
    relaisActif = false;
    delestageVerrouille = true;
    digitalWrite(PIN_RELAIS, LOW);
  } else if (delestageVerrouille && tension >= SEUIL_DEVERROUILLAGE_V) {
    delestageVerrouille = false;
    Serial.println("[SECURITE] Seuil 12.40V atteint -> Deverrouille (attente ordre manuel Web).");
  }
}

void afficherLcd(float tension, float temperature) {
  char ligne1[17];
  char ligne2[17];
  const char* etat = "NORMAL";

  if (delestageVerrouille || tension <= SEUIL_COUPURE_V) {
    etat = "LOCK";
  } else if (tension >= SEUIL_CHARGE_V) {
    etat = "CHARGE";
  }

  snprintf(ligne1, sizeof(ligne1), "%5.2fV   %4.1fC", tension, temperature);
  snprintf(ligne2, sizeof(ligne2), "R:%-3s  %-9s", relaisActif ? "ON" : "OFF", etat);

  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print(ligne1);

  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(ligne2);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAIS, OUTPUT);
  digitalWrite(PIN_RELAIS, LOW);

  sensors.begin();

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Station Solaire");
  lcd.setCursor(0, 1);
  lcd.print("Connexion WiFi..");

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connexion Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connecte.");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Wi-Fi connecte");
  delay(800);
}

void loop() {
  float tension = lireTensionBatterie();
  float temperature = lireTemperature();

  appliquerSecurite(tension);

  if (millis() - dernierLcd >= 500) {
    dernierLcd = millis();
    afficherLcd(tension, temperature);
  }

  if (millis() - dernierEnvoi >= INTERVALLE_MS) {
    dernierEnvoi = millis();

    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      String url = String(SERVER_URL);
      WiFiClientSecure secureClient;
      if (url.startsWith("https://")) {
        // Pour la production finale, remplacer setInsecure() par setCACert(...)
        secureClient.setInsecure();
        http.begin(secureClient, url);
      } else {
        http.begin(url);
      }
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
        bool ordreWeb = (reponse.indexOf("\"commande_relais\":true") != -1) ||
                        (reponse.indexOf("\"commande_relais\": true") != -1);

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
