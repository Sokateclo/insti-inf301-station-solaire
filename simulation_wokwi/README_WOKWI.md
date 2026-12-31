# Simulation Wokwi - Station solaire ESP32

## Firmware unique

Le projet utilise un seul client IoT léger dans `firmware/station_solaire/` (`config.h` et `station_solaire.ino`). Le basculement entre la simulation Wokwi et la carte réelle se fait avec une seule ligne dans `config.h` :

- Laisser `#define MODE_SIMULATION_WOKWI` décommenté pour Wokwi.
- Commenter `#define MODE_SIMULATION_WOKWI` avant le téléversement sur l'ESP32 réel.

Sur le site **wokwi.com**, créez un projet **Arduino ESP32** (`sketch.ino`), et non un projet ESP-IDF (`main.c`). Ajoutez `config.h`, `station_solaire.ino` (dans `sketch.ino`), `simulation_wokwi/diagram.json` et `simulation_wokwi/libraries.txt`.

## Bibliothèques requises (`libraries.txt`)

- `LiquidCrystal I2C` (ainsi que `OneWire` et `DallasTemperature` si le capteur DS18B20 est câblé)

## Cadence et synchronisation

- Sécurité batterie autonome toutes les `50 ms` (coupure et verrouillage à `<= 11,50 V`, reprise manuelle autorisée à `>= 12,40 V`).
- Envoi HTTP `POST /api/mesures` vers `backend/app.py` toutes les `1000 ms` (`1 s`) avec `http.setReuse(false)` et `http.setTimeout(1500)`.
- Rafraîchissement de l'écran LCD 16x2 I2C (`0x27`, `GPIO 21` SDA / `GPIO 22` SCL) toutes les `500 ms`.
- Rafraîchissement de l'interface web (`GET /api/etat`) toutes les `1000 ms` (`1 s`).

## Lancer en local

1. Démarrer le serveur Flask : `python3 backend/app.py` (écoute sur `http://0.0.0.0:8000`).
2. Sur l'ESP32 ou Wokwi, ouvrir le moniteur série à `115200` bauds et vérifier l'affichage `Serveur: OK`.
3. Ouvrir `http://localhost:8000` dans le navigateur pour suivre la tension et piloter le relais en temps réel.
