#pragma once
#include <Arduino.h>

// =========================================================================
// INTERRUPTEUR UNIQUE : SIMULATION vs ESP32 REEL
// - Laisser decommente pour tester sur Wokwi navigateur (wokwi.com)
// - Commenter (ajouter // devant) avant de televerser sur l'ESP32 reel
// =========================================================================
#define MODE_SIMULATION_WOKWI

#ifdef MODE_SIMULATION_WOKWI
  // --- CONFIGURATION SIMULATION WOKWI (HTTPS vers Render) ---
  static constexpr char STA_SSID[]   = "Wokwi-GUEST";
  static constexpr char STA_PASS[]   = "";
  static constexpr char SERVER_URL[] = "https://insti-inf301-station-solaire.onrender.com/api/mesures";
  static constexpr bool RELAY_ACTIVE_LOW = false; // Relais virtuel Wokwi actif a HIGH
  static constexpr float CALIB_FACTOR    = 1.000f;
  static constexpr uint32_t SEND_INTERVAL_MS = 3000;
  static constexpr uint16_t HTTP_TIMEOUT_MS  = 8000;
#else
  // --- CONFIGURATION ESP32 REEL (reseau local) ---
  static constexpr char STA_SSID[]   = "NOM_DE_TON_WIFI";       // <-- A remplir
  static constexpr char STA_PASS[]   = "MOT_DE_PASSE_WIFI";     // <-- A remplir
  static constexpr char SERVER_URL[] = "http://192.168.1.15:8000/api/mesures";
  static constexpr bool RELAY_ACTIVE_LOW = true;  // Module relais physique 5 V optocouple
  static constexpr float CALIB_FACTOR    = 1.000f; // Ajustable au multimetre
  static constexpr uint32_t SEND_INTERVAL_MS = 1000;
  static constexpr uint16_t HTTP_TIMEOUT_MS  = 1500;
#endif

// Cle API optionnelle (laisser vide "" si API_KEY n'est pas definie cote Python)
static constexpr char API_KEY[] = "";

// --- BROCHAGE MATERIEL ---
static constexpr uint8_t PIN_ADC_BAT = 34;
static constexpr uint8_t PIN_DS18B20 = 4;
static constexpr uint8_t PIN_RELAIS  = 26;
static constexpr uint8_t I2C_SDA     = 21;
static constexpr uint8_t I2C_SCL     = 22;
static constexpr uint8_t LCD_ADDRESS = 0x27;
static constexpr uint8_t LCD_COLUMNS = 16;
static constexpr uint8_t LCD_ROWS    = 2;

// --- PONT DIVISEUR & SEUILS BATTERIE ---
static constexpr float R1 = 47000.0f;
static constexpr float R2 = 10000.0f;

static constexpr float V_SEUIL_BAS     = 11.50f;
static constexpr float V_SEUIL_REPRISE = 12.40f;
static constexpr float V_SEUIL_HAUT    = 15.00f;
static constexpr float V_SEUIL_CHARGE  = 13.20f;
