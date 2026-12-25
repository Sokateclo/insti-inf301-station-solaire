# Validation technique et protocole de tests des composants (Rapport de projet)

Avant l'assemblage final du prototype de la station solaire, chaque composant matériel a fait l'objet d'une validation théorique et d'une procédure de test unitaire sur table. Cette démarche garantit la compatibilité électrique des étages, la sécurité de l'entrée analogique de l'ESP32 et la fiabilité de l'alimentation.

## 1. Validation de la chaîne de mesure et de protection

### 1.1 Résistances du pont diviseur (47 kΩ 1 W 5 % et 10 kΩ 1/2 W 5 %)

Le pont diviseur abaisse la tension batterie vers l'entrée `GPIO 34` (`ADC1_CH6`) avec un rapport nominal `R2 / (R1 + R2) = 10 / 57` (soit environ `0,1754`). La puissance dissipée dans le pont reste inférieure à `0,003 W`, ce qui rend les résistances de `1 W` et `0,5 W` largement surdimensionnées thermiquement tout en offrant des broches plus rigides pour le maintien sur breadboard.

Bien que la tolérance des résistances approvisionnées soit de **5 %**, l'utilisation de lots de deux composants par valeur permet une sélection à l'ohmmètre : chaque résistance est mesurée avant montage afin de retenir la paire la plus proche de `47 kΩ` et `10 kΩ`. L'écart résiduel exact est ensuite compensé numériquement par le paramètre `CALIB_FACTOR` défini dans `firmware/station_solaire/config.h`.

### 1.2 Diode Zener 3,1 V (1 W)

Le choix d'une diode Zener de **3,1 V (1 W)** en remplacement d'une 3,3 V renforce la marge de sécurité de l'ESP32 :

- Sur la plage utile de la batterie (de `10,0 V` à `15,0 V`), la tension théorique au nœud ADC évolue entre **1,75 V** et **2,63 V**, bien en dessous du seuil de conduction de la diode.
- La Zener de 3,1 V ne commence à conduire que lorsque la tension batterie dépasse **17,67 V** (`3,1 V × 57 / 10`). Elle n'altère donc pas la mesure en fonctionnement normal et écrête plus tôt qu'une diode de 3,3 V en cas de surtension.
- Lors de l'étalonnage au multimètre autour de **14,8 V**, un contrôle spécifique vérifie que le début du coude de conduction de la Zener ne provoque pas d'atténuation mesurable de la tension `V_ADC` (quelques millivolts éventuels sont compensés par `CALIB_FACTOR`).

### 1.3 Condensateur de filtrage (100 nF / 25 V)

Monté en parallèle sur `R2` entre `V_ADC` et `GND`, le condensateur céramique de `100 nF` forme avec la résistance équivalente de Thévenin du pont (`R_TH = R1 // R2 ≈ 8,25 kΩ`) un filtre passe-bas du premier ordre de fréquence de coupure d'environ `193 Hz`, atténuant les ondulations hautes fréquences issues du régulateur PWM. Sa tension de service de **25 V** est largement supérieure à la tension maximale du nœud ADC (`< 3,1 V`). Un test de continuité préalable au multimètre confirme l'absence de court-circuit interne.

## 2. Validation de l'étage d'alimentation et des protections

### 2.1 Convertisseur Buck DC-DC MP1584EN

Le régulateur à découpage `MP1584EN` accepte une tension d'entrée de **4,5 V à 28 V** et peut délivrer jusqu'à **3 A**, couvrant amplement le courant appelé par l'ESP32, l'afficheur LCD et le relais (environ `300 mA` au total).

Le potentiomètre miniature du `MP1584EN` étant particulièrement sensible et souvent pré-réglé d'usine au-dessus de `5 V`, une procédure de test et de réglage à vide est appliquée avant toute connexion au microcontrôleur :

1. Alimentation du module `MP1584EN` seul sur la batterie 12 V (via protection par fusible).
2. Mesure continue de la tension de sortie (`OUT+` / `OUT-`) au voltmètre DC.
3. Ajustement fin du potentiomètre jusqu'à obtenir exactement **5,00 V** stables.
4. Blocage mécanique de la vis de réglage par une goutte de vernis ou de colle avant le raccordement à la broche `VIN` de l'ESP32.

### 2.2 Fusibles rapides en verre 2 A / 250 V (porte-fusibles T5x20)

Deux protections par fusibles `2 A` sont intégrées au montage :

- **Porte-fusible 1 (`2 A`) sur la ligne d'alimentation (Buck + Relais) :** ce calibre protège efficacement la batterie 12 V / 7 Ah (CcLAMP CL-1207) contre les surintensités. Il impose d'utiliser une charge de test 12 V consommant moins de `1,5 A`, telle qu'une ampoule LED 12 V de **5 W à 10 W** (`0,4 A` à `0,8 A`).
- **Porte-fusible 2 (`2 A`) sur la ligne de mesure (`BAT+` vers `R1`) :** il assure la protection du conducteur de prise de mesure contre tout court-circuit franc vers la masse.

La continuité de chaque fusible est vérifiée à l'ohmmètre avant la mise en service.

## 3. Validation des modules numériques, d'interface et de câblage

- **Module Wi-Fi ESP32S :** vérifié en alimentation `5,00 V` sur `VIN` après contrôle du Buck, puis testé sur les broches `GPIO 34` (ADC), `GPIO 26` (relais) et `GPIO 21`/`GPIO 22` (bus I2C).
- **Écran LCD 16x02 I2C (PCF8574) :** raccordé par câbles Dupont Mâle-Femelle (M-F) sur la breadboard, testé pour l'initialisation I2C (adresse `0x27`) et le réglage du contraste.
- **Module relais 1 canal 5 V optocouplé :** raccordé par câbles Dupont M-F, testé à vide pour confirmer le niveau logique de commande (`RELAY_ACTIVE_LOW`) et la fermeture effective du contact `COM`/`NO` au multimètre.
- **Câblage et connectique :** la breadboard 830 points (liaisons par câbles Dupont Mâle-Mâle) est strictement dédiée aux signaux basse tension. Le circuit de puissance 12 V est câblé en fil souple cuivre `1,5 mm2` avec cosses plates femelles isolées Faston (`4,8 mm` format F1 ou `6,35 mm` format F2, vérifiées à la règle sur les languettes de la batterie `CcLAMP CL-1207`, serties sur `6 mm` de fil dénudé et testées en traction, puis enfoncées jusqu'à la butée et recouvertes de ruban isolant), borniers à vis `KF301` (pas `5,08 mm`) ou dominos électriques, et interrupteur manuel ON/OFF.

## 4. Tableau récapitulatif des tests unitaires (à compléter lors des essais)

| Composant | Test effectué | Critère d'acceptation | Valeur mesurée / Observation | Statut |
|---|---|---|---|---|
| Résistance `R1` (47 kΩ 1 W 5 %) | Mesure à l'ohmmètre | Sélection de la plus proche de 47,0 kΩ | `______ kΩ` | À valider |
| Résistance `R2` (10 kΩ 1/2 W 5 %) | Mesure à l'ohmmètre | Sélection de la plus proche de 10,0 kΩ | `______ kΩ` | À valider |
| Diode Zener 3,1 V (1 W) | Test diode + contrôle à `V_BAT ≈ 14,8 V` | Polarité correcte ; absence d'écrêtage sous 15 V | `V_ADC(14,8 V) = ______ V` | À valider |
| Condensateur 100 nF / 25 V | Test continuité à l'ohmmètre | Pas de court-circuit (`R -> infini`) | `______` | À valider |
| Buck `MP1584EN` | Réglage à vide sur batterie 12 V | Sortie stable à `5,00 V` avant connexion ESP32 | `V_OUT = ______ V` | À valider |
| Fusibles 2 A / 250 V (x 2) | Test continuité à l'ohmmètre | Continuité franche (`R ≈ 0 Ω`) | `______` | À valider |
| Relais 5 V optocouplé | Commande `GPIO 26` + test `COM`/`NO` | Commutation franche, logique vérifiée | `______` | À valider |
| LCD 16x02 I2C | Scan / affichage texte de test | Affichage lisible à l'adresse `0x27` | `______` | À valider |
| Charge LED 12 V (5-10 W) | Mesure courant en fonctionnement | Courant `< 1,5 A` (compatible fusible 2 A) | `I_charge = ______ A` | À valider |
| Cosses Faston batterie (`CcLAMP CL-1207`) | Mesure languette (F1/F2), test de traction après sertissage et isolation | Largeur exacte (`4,8` ou `6,35 mm`), fil bloqué sans glisser, cosse en butée et isolée | `Largeur = ______ mm` | À valider |
