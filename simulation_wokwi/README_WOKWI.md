# Simulation Wokwi — Station solaire ESP32

## Préparer le firmware

Compiler `firmware/station_solaire/station_solaire.ino` pour une carte **ESP32 DevKitC V4** avec les bibliothèques Arduino `LiquidCrystal_I2C` et le cœur ESP32. Placer les binaires résultants sous `firmware/station_solaire/build/` avec les noms `station_solaire.ino.bin` et `station_solaire.ino.elf` (ou adapter les chemins dans `wokwi.toml`).

## Lancer

- **Extension VS Code Wokwi** : ouvrir `simulation_wokwi/diagram.json`, puis lancer *Wokwi: Start Simulator*. Vérifier que `wokwi.toml` est à la racine du projet Wokwi.
- **Site wokwi.com** : créer une simulation ESP32, importer/reproduire le diagramme depuis `diagram.json`, puis téléverser le firmware compilé. La passerelle HTTP `net.forward` de l’extension locale n’est pas disponible dans le simulateur du site.

Avec la passerelle réseau active, ouvrir **http://localhost:8180/** dans le navigateur du PC pour accéder à l’interface servie par l’ESP32. Le moniteur série est configuré à 115200 bauds.

## Potentiomètre et seuils

Le potentiomètre représente la sortie du pont diviseur : sa course complète de 0 à 3,3 V simule environ 0 à 18,81 V batterie (facteur `(47 kΩ + 10 kΩ) / 10 kΩ`).

- **11,5 V** : environ **61 %** de la course. La protection coupe immédiatement la charge et la verrouille.
- **12,4 V** : environ **66 %** de la course. Au-dessus de ce seuil, le verrouillage est levé et la charge peut être réactivée.
- **13,2 V** : indication de charge solaire.
- **Plus de 15,0 V** : alerte de surtension.

La mesure simulée dépend également de l’atténuation ADC et du calibrage du firmware ; ajuster `CALIB_FACTOR` après comparaison au multimètre lors d’un montage réel.
