# Simulation Wokwi - Station solaire ESP32

## Firmware unique

Le projet utilise un seul firmware unifié dans `esp32/station_solaire.ino`, compatible à la fois avec Wokwi (`#define MODE_SIMULATION 1`) et avec la carte réelle (`#define MODE_SIMULATION 0`).

Sur le site **wokwi.com**, créez impérativement un projet **Arduino ESP32** (`sketch.ino`), et non un projet ESP-IDF (`main.c`). Copiez le contenu de `esp32/station_solaire.ino` dans `sketch.ino`, le contenu de `simulation_wokwi/diagram.json` dans `diagram.json`, et le contenu de `simulation_wokwi/libraries.txt` dans `libraries.txt`.

## Bibliothèques requises (`libraries.txt`)

- `OneWire`
- `DallasTemperature`
- `LiquidCrystal I2C`

## Matériel simulé (`diagram.json`)

- **ESP32 DevKitC V4** : contrôleur principal.
- **Potentiomètre sur `GPIO 34`** : simule la sortie du pont diviseur (0 à 3,3 V). Avec `FACTEUR_DIVISEUR = 5.0`, la course complète correspond à 0 à 16,5 V batterie.
- **Capteur DS18B20 sur `GPIO 4`** : mesure la température avec sa résistance de pull-up de `4,7 kΩ` reliée à `3V3`.
- **Écran LCD 16x2 I2C (`0x27`)** : branché sur `GPIO 21` (`SDA`) et `GPIO 22` (`SCL`), affiche la tension, la température, l'état du relais (`ON`/`OFF`) et le mode (`NORMAL`, `CHARGE`, `LOCK`).
- **Relais sur `GPIO 26`** : pilote la LED de charge via une résistance série de `220 Ω`.

## Lancer la simulation

Sur **wokwi.com**, collez `sketch.ino`, `diagram.json` et `libraries.txt`, renseignez l'URL HTTPS de votre service Render dans `SERVER_URL` (par défaut `https://insti-inf301-station-solaire.onrender.com/api/mesures`), puis démarrez la simulation. Le moniteur série fonctionne à `115200` bauds.

Avec l'**extension VS Code Wokwi**, compilez `esp32/station_solaire.ino` vers `esp32/build/` (`station_solaire.ino.bin` et `station_solaire.ino.elf`), puis lancez *Wokwi: Start Simulator* depuis `simulation_wokwi/diagram.json`.

## Seuils de protection

- `11,50 V` : coupure immédiate du relais et verrouillage (`LOCK`).
- `12,40 V` : levée du verrouillage (la lampe reste éteinte jusqu'à un ordre manuel depuis l'interface web).
- `13,20 V` : affichage du régime `CHARGE` (charge solaire).
