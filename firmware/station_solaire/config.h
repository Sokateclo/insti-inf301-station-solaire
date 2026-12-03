#pragma once

#define MODE_SIMULATION_WOKWI true
#include <Arduino.h>

// Réseau hybride : point d’accès local et connexion station.
static constexpr char AP_SSID[] = "Station_Solaire_INSTI";
static constexpr char AP_PASS[] = "12345678";
// Wokwi-GUEST ne demande pas de mot de passe. Pour le Wi-Fi réel, remplacer
// ces valeurs par le SSID et le mot de passe du réseau local.
static constexpr char STA_SSID[] = "Wokwi-GUEST";
static constexpr char STA_PASS[] = "";

static constexpr uint8_t PIN_ADC_BAT = 34;
static constexpr uint8_t PIN_RELAIS = 26;
static constexpr uint8_t I2C_SDA = 21;
static constexpr uint8_t I2C_SCL = 22;
static constexpr uint8_t LCD_ADDRESS = 0x27;
static constexpr uint8_t LCD_COLUMNS = 16;
static constexpr uint8_t LCD_ROWS = 2;

static constexpr float R1 = 47000.0f;
static constexpr float R2 = 10000.0f;
// À ajuster lors de l’étalonnage réel au multimètre.
static constexpr float CALIB_FACTOR = 1.000f;

static constexpr float V_SEUIL_BAS = 11.50f;
static constexpr float V_SEUIL_REPRISE = 12.40f;
static constexpr float V_SEUIL_HAUT = 15.00f;
static constexpr float V_SEUIL_CHARGE = 13.20f;
// Passer MODE_SIMULATION_WOKWI à false avant le téléversement sur l’ESP32 réel.
#if MODE_SIMULATION_WOKWI
static constexpr bool RELAY_ACTIVE_LOW = false;  // Relais virtuel Wokwi actif à HIGH.
#else
static constexpr bool RELAY_ACTIVE_LOW = true;   // Module relais physique 5 V optocouplé.
#endif
