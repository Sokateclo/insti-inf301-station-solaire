# Protocole de câblage et de tests unitaires des composants

Ce document décrit les vérifications unitaires à effectuer avant la mise sous tension complète de la station solaire, ainsi que les consignes de câblage physique sur breadboard et sur le circuit de puissance 12 V. Aucun composant actif (notamment l'ESP32) ne doit être raccordé avant la validation de l'étage d'alimentation et de la chaîne de mesure.

## 1. Règles de sécurité préalables

- **Masse commune (`GND`) :** ne jamais relier la borne `LOAD-` du régulateur solaire PWM à la masse commune `GND` (`BAT-`). Prélever l'alimentation et la mesure de tension directement aux bornes `BAT+` et `BAT-` de la batterie.
- **Séparation puissance / signal :** la breadboard (830 points) est réservée exclusivement aux signaux basse tension (ESP32, pont diviseur, Zener, condensateur, liaisons I2C et commande du relais). Le courant de la charge 12 V ne doit jamais transiter par la breadboard.
- **Coupure générale :** installer l'interrupteur ON/OFF en tête du montage pour pouvoir isoler rapidement la station lors des essais.

## 2. Tests unitaires des composants avant câblage

### 2.1 Résistances du pont diviseur (47 kΩ 1 W 5 % et 10 kΩ 1/2 W 5 %)

Le pont diviseur utilise des résistances de puissance surdimensionnée (1 W et 0,5 W pour une dissipation réelle d'environ 0,003 W), ce qui assure une meilleure tenue mécanique dans la breadboard grâce à des pattes plus épaisses.

1. Passer le multimètre en mode ohmmètre (calibre 200 kΩ ou automatique).
2. Mesurer individuellement chaque résistance du lot (deux de 47 kΩ et deux de 10 kΩ).
3. Sélectionner la résistance la plus proche de `47,0 kΩ` pour `R1` et celle la plus proche de `10,0 kΩ` pour `R2`.
4. Consigner les valeurs exactes mesurées (`R1_mes` et `R2_mes`) pour ajuster le facteur correctif `CALIB_FACTOR` dans `firmware/station_solaire/config.h`.

### 2.2 Diode Zener 3,1 V (1 W)

Avec `R1 = 47 kΩ` et `R2 = 10 kΩ`, la tension au nœud ADC reste comprise entre **1,75 V** (batterie à 10,0 V) et **2,63 V** (batterie à 15,0 V). La diode Zener de 3,1 V ne commence à conduire que si la tension batterie dépasse **17,67 V** : elle ne perturbe pas la plage de mesure normale tout en protégeant l'entrée GPIO 34 plus tôt qu'une diode 3,3 V.

1. Vérifier la polarité de la diode au multimètre (mode test diode) : repérer l'anneau indiquant la **cathode**.
2. Lors du câblage, relier la **cathode** au nœud `V_ADC` et l'**anode** à `GND`.
3. Lors de l'étalonnage sur alimentation stabilisée autour de **14,8 V**, vérifier au multimètre que le début de conduction (coude Zener) ne fait pas chuter `V_ADC` de quelques millivolts. En cas de léger écart, ajuster `CALIB_FACTOR` dans `config.h`.

### 2.3 Condensateur céramique 100 nF / 25 V

1. Vérifier l'absence de court-circuit au multimètre (test de continuité / ohmmètre : la résistance doit tendre vers l'infini).
2. La tension maximale au nœud ADC étant inférieure à 3,1 V, la tenue en tension de 25 V offre une marge de sécurité largement suffisante pour le filtrage du bruit haute fréquence en parallèle sur `R2`.

### 2.4 Convertisseur Buck DC-DC MP1584EN (réglage impératif à vide)

Le module MP1584EN accepte une tension d'entrée de **4,5 V à 28 V** et délivre jusqu'à **3 A**, ce qui couvre largement la consommation totale de la station (ESP32, LCD I2C et bobine du relais, soit environ 300 mA). Son potentiomètre miniature est très sensible et souvent réglé d'usine au-dessus de 5 V.

1. **Ne pas brancher l'ESP32 ni les périphériques** à la sortie du Buck avant le réglage.
2. Raccorder uniquement l'entrée `IN+` / `IN-` du MP1584EN sur la batterie 12 V (via le porte-fusible 2 A et l'interrupteur ON/OFF).
3. Mesurer la tension de sortie entre `OUT+` et `OUT-` au voltmètre DC.
4. Tourner délicatement la vis du potentiomètre avec un tournevis fin jusqu'à lire exactement **5,00 V** stables.
5. Immobiliser la vis de réglage avec une goutte de vernis ou de colle avant tout raccordement à l'ESP32 (`VIN` / `GND`).

### 2.5 Fusibles en verre 2 A / 250 V et porte-fusibles T5x20

Deux porte-fusibles T5x20 équipés de fusibles rapides 2 A sont installés :

1. **Contrôle préalable :** vérifier la continuité de chaque fusible à l'ohmmètre (résistance proche de 0 Ω) avant insertion.
2. **Porte-fusible 1 (2 A) - Ligne d'alimentation et de puissance (Buck + Relais) :** ce calibre protège efficacement la batterie 12 V / 7 Ah (CcLAMP CL-1207), à condition d'utiliser une charge de test 12 V consommant **moins de 1,5 A** (par exemple une ampoule LED 12 V de 5 W à 10 W, soit 0,4 A à 0,8 A).
3. **Porte-fusible 2 (2 A) - Ligne de mesure (`BAT+` vers `R1 = 47 kΩ`) :** protège le conducteur de prise de mesure contre tout court-circuit franc vers la masse.

### 2.6 Périphériques basse tension (ESP32S, LCD 16x02 I2C, relais 5 V optocouplé)

1. **Module relais 1 canal 5 V optocouplé :** alimenter en 5 V (issu du Buck réglé à 5,00 V), injecter un signal logique sur `IN` (`GPIO 26`) et vérifier si le déclenchement est actif à l'état bas (`RELAY_ACTIVE_LOW = true`) ou à l'état haut, ainsi que la continuité entre `COM` et `NO` au multimètre lors de la commutation.
2. **Écran LCD 16x02 I2C (PCF8574) :** raccorder `VCC` au 5 V, `GND` à la masse commune, `SDA` à `GPIO 21` et `SCL` à `GPIO 22`. Vérifier l'adresse I2C (`0x27` par défaut dans `config.h`) et ajuster le potentiomètre de contraste au dos du module si nécessaire.
3. **Module Wi-Fi ESP32S :** alimenter par `VIN` (5,00 V) et `GND` uniquement après validation du Buck et du pont diviseur. Vérifier que la tension appliquée sur `GPIO 34` ne dépasse jamais 3,3 V avant de relier le nœud `V_ADC`.

## 3. Consignes de câblage physique

### 3.1 Raccordement de puissance (hors breadboard)

- **Liaisons batterie :** utiliser du fil souple en cuivre **1,5 mm2** (rouge pour `+`, noir pour `-`) muni de **cosses plates femelles isolées Faston** (4,8 mm ou 6,35 mm selon les languettes de la batterie CcLAMP CL-1207).
- **Dérivations et raccordements :** utiliser des **borniers à vis KF301 (pas 5,08 mm)** ou une **barrette de dominos électriques** pour raccorder proprement les fils souples 1,5 mm2 et réaliser la dérivation depuis la batterie vers les porte-fusibles, le Buck et le circuit de la charge.
- **Charge de test :** raccorder l'ampoule LED 12 V DC (5 W à 10 W) avec sa douille en série avec le contact `COM` / `NO` du relais, protégée par le porte-fusible 2 A.

#### Procédure de pose et de vérification des cosses Faston sur la batterie CcLAMP CL-1207

1. **Mesurer la largeur de la languette batterie (règle graduée) :** mesurer la largeur de la languette métallique sur le dessus de la batterie `CcLAMP CL-1207` : soit environ `4,8 mm` (format F1, le plus fréquent sur les batteries 7 Ah), soit `6,35 mm` (format F2). Utiliser la taille correspondante. *Vérification :* la largeur exacte en millimètres est connue avant montage (si des cosses `6,35 mm` doivent être montées sur une languette de `4,8 mm`, resserrer légèrement les deux rebords repliés de la cosse à la pince plate avant de l'enfiler).
2. **Sertir le fil souple dans le manchon bleu (pince à sertir ou pince plate) :** dénuder l'extrémité du fil souple `1,5 mm2` sur environ `6 mm`, enfoncer les brins de cuivre jusqu'au fond du tube bleu, puis écraser fermement le milieu du manchon bleu avec une pince pour comprimer le métal sur le fil. *Vérification :* en tirant fermement sur le fil d'une main et sur la cosse de l'autre, le fil reste bloqué sans glisser.
3. **Clipser sur la batterie et sécuriser (ruban isolant) :** enfiler la glissière métallique à fond sur la languette de la batterie (une cosse sur le fil rouge pour `+`, une cosse sur le fil noir pour `-`), puis recouvrir la partie métallique apparente avec du ruban isolant. *Vérification :* la cosse est enfoncée jusqu'à la butée, ne bouge pas latéralement et aucune surface métallique nue n'est visible au niveau des bornes.

### 3.2 Interconnexions de signal (sur breadboard 830 points)

- **Câbles Dupont Mâle-Femelle (M-F) :** relier directement les broches mâles de l'écran LCD I2C (`VCC`, `GND`, `SDA`, `SCL`) et du module relais (`VCC`, `GND`, `IN`) vers la breadboard.
- **Câbles Dupont Mâle-Mâle (M-M) :** réaliser toutes les liaisons internes sur la breadboard (pont diviseur `R1`/`R2`, diode Zener `D1`, condensateur `C1`, raccordement vers `GPIO 34`, rails `5 V` et `GND`).
