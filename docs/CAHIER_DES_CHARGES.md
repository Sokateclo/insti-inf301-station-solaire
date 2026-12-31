# Cahier des charges

## Station de contrôle et de supervision à distance d'une installation solaire photovoltaïque

**Thème 10 - UE INF301 : Informatique Industrielle**
**Année académique : 2026-2027**

---

## Section 1 : Contexte et Identification du Projet

### 1.1 Cadre académique

Ce projet est mené à l'Institut National Supérieur de Technologie Industrielle (INSTI-Lokossa), au sein de l'Université Nationale des Sciences, Technologies, Ingénierie et Mathématiques (UNSTIM). Il s'inscrit dans la filière Génie Électrique et Informatique (GEI2IT), 2e année, Semestre 3, pour l'unité d'enseignement INF301 (Informatique Industrielle) dispensée par Ing. Quentin S. CHOUKPIN durant l'année académique 2026-2027.

Il correspond au thème 10 et mobilise une équipe de 5 étudiants (noms à compléter par l'équipe). L'ensemble des sources et livrables est suivi sur le dépôt GitHub [Sokateclo/insti-inf301-station-solaire](https://github.com/Sokateclo/insti-inf301-station-solaire.git).

### 1.2 Présentation et problématique

Le projet consiste à concevoir une station embarquée permettant de surveiller une installation photovoltaïque autonome et de protéger sa batterie. La station mesure la tension de la batterie 12 V, la rend visible localement et la publie sur une interface web accessible depuis un réseau Wi-Fi. Elle pilote une charge de test afin d'éviter une décharge profonde et signale les situations anormales.

Le système doit rester utilisable sur site même en l'absence d'un réseau Wi-Fi existant. La mesure et la commande sont réalisées par un ESP32, avec un affichage LCD local et un point d'accès de secours.

### 1.3 Périmètre

Le périmètre couvre le conditionnement de la mesure de tension, l'acquisition par l'ESP32, l'affichage LCD, la commande d'un relais de charge et une interface web embarquée. La conception documentaire et les simulations précèdent les essais avec l'installation réelle. Le prototype n'est pas un instrument de mesure certifié ni un dispositif de protection destiné à remplacer le régulateur de charge.

---

## Section 2 : Objectifs et Exigences Fonctionnelles

### 2.1 Objectifs

1. Mesurer en continu la tension aux bornes d'une batterie solaire nominale de 12 V.
2. Présenter clairement les mesures et l'état du système à proximité de l'installation et à distance.
3. Commander une charge de test et prévenir les dommages liés à une décharge profonde.
4. Valider progressivement le montage par simulation, mesures sur table et essais en conditions réelles.

### 2.2 Exigences fonctionnelles

| Référence | Exigence | Critère d'acceptation |
|---|---|---|
| EF-01 | Mesurer la tension batterie sur la plage de fonctionnement visée | Plage utile : 10,0 à 15,0 V ; précision cible ± 0,1 V après calibrage et comparaison avec un multimètre de référence |
| EF-02 | Afficher localement les informations | LCD 16×2 I2C affichant la tension, l'état de charge (ON/OFF) et les alertes utiles |
| EF-03 | Superviser et commander à distance | Interface web servie par l'ESP32, avec échanges de données et commandes sur le réseau local |
| EF-04 | Assurer la connectivité sur site | Mode hybride Wi-Fi Station et point d'accès de secours nommé `Station_Solaire_INSTI` |
| EF-05 | Protéger la batterie de la décharge profonde | Délestage automatique de la charge lorsque V_bat ≤ 11,5 V ; réarmement seulement lorsque V_bat ≥ 12,4 V |
| EF-06 | Signaler une surtension | Alerte lorsque V_bat > 15,0 V |

La commande manuelle à distance ne doit pas neutraliser la protection basse tension. En état de protection, la charge reste délestée jusqu'à ce que le seuil de réarmement soit atteint. L'hystérésis évite les commutations répétées au voisinage du seuil.

---

## Section 3 : Architecture Matérielle et Dimensionnement

### 3.1 Chaîne de mesure

La mesure est prélevée directement entre BAT+ et BAT- de la batterie, puis abaissée par un pont diviseur avant d'être appliquée à l'entrée analogique de l'ESP32 :

- **R1 = 47 kΩ, tolérance 1 %**, entre BAT+ et le nœud de mesure ADC.
- **R2 = 10 kΩ, tolérance 1 %**, entre le nœud ADC et GND (BAT-).
- Rapport de division : `R2 / (R1 + R2) = 10 / 57`.
- Pour une batterie à 18,81 V, le nœud ADC atteint environ 3,30 V. Cette limite correspond au calcul nominal du diviseur ; tolérances, transitoires et caractéristiques de l'ADC doivent être prises en compte lors de la validation.
- Convertisseur ADC ESP32 : 12 bits, lecture prévue sur ADC1.

### 3.2 Protection et filtrage analogiques

La branche de mesure comprend un fusible rapide de **500 mA** en tête, une diode Zener **3,3 V (1N4728A)** et un condensateur céramique **100 nF** en parallèle sur R2. Le fusible protège la branche contre certains défauts de câblage ; la Zener et le condensateur contribuent respectivement à limiter les surtensions et à filtrer le bruit. Leur comportement réel, leur dissipation et la protection de l'entrée doivent être vérifiés en simulation et sur table.

### 3.3 Alimentation

Un convertisseur Buck **LM2596**, alimenté depuis la batterie via un fusible **5 A**, fournit le **5 V** nécessaire au système. Le raccordement du convertisseur et le courant admissible doivent être vérifiés avant mise sous tension. La masse du système de mesure est commune à BAT-.

### 3.4 Plan de brochage ESP32

| Fonction | Broche ESP32 | Raccordement / remarque |
|---|---|---|
| Mesure analogique | GPIO 34 (ADC1_CH6) | Nœud du pont diviseur protégé |
| Commande relais | GPIO 26 | Entrée du module relais 5 V optocouplé ; vérifier la logique active du module |
| I2C SDA | GPIO 21 | Écran LCD 16×2 avec adaptateur PCF8574 |
| I2C SCL | GPIO 22 | Écran LCD 16×2 avec adaptateur PCF8574 |
| Alimentation | VIN | 5 V fourni par le Buck |
| Référence commune | GND | Reliée à BAT- |

### 3.5 Règle de sécurité critique

**Ne jamais relier la borne LOAD- d'un régulateur PWM à la masse commune GND (BAT-).** Certains régulateurs commutent cette borne côté négatif ; une liaison directe pourrait court-circuiter leur étage de commande. Prélever la mesure de tension et alimenter la station directement sur les bornes **BAT+ et BAT-**. Avant le câblage, consulter la documentation du régulateur utilisé et vérifier sa topologie.

---

## Section 4 : Bilan Matériel (Acquis vs À Acquérir)

### 4.1 Matériel déjà acquis

| Équipement | Caractéristiques prévues |
|---|---|
| Batterie solaire | 12 V / 7 Ah, technologie AGM ou GEL |
| Panneau photovoltaïque | 20-30 W / 12 V |
| Régulateur solaire PWM | 12 V / 10 A minimum |

### 4.2 Matériel électronique et câblage complémentaire

| Équipement | Quantité indicative | Rôle |
|---|---:|---|
| ESP32 DevKit V1 | 1 | Acquisition, réseau et commande |
| Module Buck 12 V → 5 V (LM2596) | 1 | Alimentation régulée |
| Module relais 1 canal 5 V optocouplé | 1 | Délestage de la charge de test |
| LCD 16×2 I2C avec PCF8574 | 1 | Affichage local |
| Résistance 47 kΩ, 1 % | 1 | R1 du pont diviseur |
| Résistance 10 kΩ, 1 % | 1 | R2 du pont diviseur |
| Diode Zener 3,3 V (1N4728A) | 1 | Limitation de la tension du nœud ADC |
| Condensateur céramique 100 nF | 1 | Filtrage du nœud de mesure |
| Porte-fusibles et fusibles rapides | 1 jeu | Fusibles 500 mA et 5 A |
| Charge de test 12 V DC | 1 | Ampoule LED 12 V ou mini-pompe compatible |
| Breadboard 830 points | 1 | Prototypage basse puissance |
| Câbles Dupont | 1 jeu | Interconnexions de signal |
| Fil souple rouge/noir 1,5 mm² | Selon besoin | Liaisons de puissance adaptées au courant |
| Cosses Faston 6,35 mm | Selon besoin | Connexion batterie / équipements |
| Borniers à vis | Selon besoin | Connexions démontables |
| Interrupteur général | 1 | Coupure manuelle de l'alimentation du prototype |

Les calibres de conducteurs, protections et connecteurs doivent être confirmés en fonction des courants mesurés et des fiches techniques des équipements. La breadboard est réservée aux signaux et ne doit pas transporter le courant de la charge de puissance.

---

## Section 5 : Organisation en 3 Lots Techniques (Équipe de 5 membres)

L'équipe répartit le travail en trois lots, avec un responsable de coordination et une validation croisée. Les noms des membres et les responsabilités individuelles seront renseignés par l'équipe.

| Lot | Intitulé | Travaux et livrables |
|---|---|---|
| Lot 1 | Câblage, Puissance & Conditionnement | Schémas EasyEDA/Proteus, dimensionnement, montage et vérification des protections ; documentation des règles de sécurité électrique |
| Lot 2 | Programmation Embarquée ESP32 | Acquisition ADC1, filtrage par moyenne glissante, calibrage eFuse et facteur correctif, hystérésis, pilotage LCD I2C, serveur HTTP et API JSON |
| Lot 3 | Interface Web de Supervision | Interface HTML5/CSS3/JS avec appels asynchrones via `fetch`, tableau de bord temps réel et verrouillage des boutons de commande lorsque la protection basse tension est active |

La mise en commun se fait par interfaces convenues : format des données JSON, polarité/état actif du relais, brochage et seuils de protection. Chaque lot documente ses essais et remonte ses résultats à l'équipe avant l'intégration.

---

## Section 6 : Plan de Simulation et Protocole de Validation

### Étape 1 - Simulation analogique SPICE

Réaliser sous EasyEDA ou Proteus le pont diviseur et son étage de protection. Effectuer un balayage DC de **0 à 22 V** en entrée pour valider la linéarité du rapport de division et observer l'écrêtage visé par la Zener à environ **3,3 V**. Vérifier les courants et la puissance dissipée dans les composants. Le modèle simulé ne remplace pas la vérification des tolérances et des caractéristiques réelles.

### Étape 2 - Simulation complète sous Wokwi

Assembler une simulation avec **ESP32, potentiomètre raccordé à GPIO 34, LCD I2C, relais et Wi-Fi**. Faire varier le potentiomètre pour couvrir les valeurs équivalentes à la plage batterie, observer l'affichage et vérifier les transitions aux seuils de 11,5 V et 12,4 V ainsi que l'alerte au-dessus de 15,0 V. Valider les routes HTTP/API et le comportement de l'interface dans les conditions prévues par le simulateur.

### Étape 3 - Essais sur table et étalonnage

Alimenter la chaîne de mesure avec une alimentation stabilisée, en commençant avec une tension basse et une limitation de courant appropriée. Comparer les mesures de la station à celles d'un multimètre de référence sur plusieurs points entre 10,0 et 15,0 V. Déterminer et consigner `CALIB_FACTOR`, vérifier la cible de précision ± 0,1 V après calibrage, puis tester le relais et l'hystérésis sans exposer la batterie à des conditions risquées.

### Étape 4 - Essais réels en conditions d'ensoleillement variable

Après revue du câblage et contrôle des polarités, connecter le montage à l'installation photovoltaïque réelle. Observer les variations de tension en charge et lors de l'évolution de l'ensoleillement, la stabilité de la connectivité, l'affichage et les alertes. Consigner les mesures, les conditions d'essai et toute anomalie. Les essais doivent être supervisés et réalisés avec des protections adaptées.

### 6.1 Critères de validation généraux

Le prototype est accepté lorsque la tension est mesurée et affichée sur la plage définie avec la précision cible après calibrage, que les états ON/OFF et alertes sont cohérents, que le délestage et le réarmement respectent leurs seuils, et que la supervision distante fonctionne via le Wi-Fi Station ou le point d'accès de secours. Les résultats de simulation et d'essais doivent être documentés pour la soutenance.
