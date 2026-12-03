# Simulation SPICE de l'étage de mesure et de protection sous EasyEDA

Ce guide décrit une simulation préalable au câblage réel. Elle vérifie le rapport du pont diviseur, l'action idéale d'une Zener et le filtrage du nœud destiné à l'ADC de l'ESP32. Elle ne remplace ni la vérification des fiches techniques, ni les essais sur table avec alimentation limitée en courant.

## 1. Circuit à reproduire

Créer un nouveau projet EasyEDA, ajouter une feuille de schéma, puis passer dans le mode **Simulation / SPICE**. Utiliser les symboles SPICE analogiques (et non uniquement les empreintes PCB). Placer les composants suivants :

| Composant à placer | Valeur / modèle | Connexion |
|---|---|---|
| Source DC `V_BAT` | 12 V initialement; variable en balayage de 0 à 22 V | Borne positive vers la résistance série; borne négative à `GND` |
| Fusible ou résistance série faible `R_SER` | 1 Ω pour représenter la résistance de câblage/fusible dans le modèle linéaire | En série entre `V_BAT+` et R1 |
| `R1` | 47 kΩ | Entre `R_SER` et le nœud `V_ADC` |
| `R2` | 10 kΩ | Entre `V_ADC` et `GND` |
| Diode Zener `D1` | `1N4728A` (ou modèle Zener nominal 3,3 V) | En parallèle sur R2 : cathode sur `V_ADC`, anode à `GND` |
| `C1` | 100 nF | En parallèle sur R2 : entre `V_ADC` et `GND` |
| Référence `GND` | 0 V SPICE | Retour de `V_BAT`, bas de R2, anode de D1 et bas de C1 |
| Sonde / étiquette de nœud | `V_ADC` | Nœud commun de R1, R2, D1 et C1 |

Le circuit est donc : `V_BAT+ → R_SER → R1 → V_ADC`; de `V_ADC` à `GND`, connecter en parallèle R2, D1 et C1. Le négatif de la source est le même `GND`. Si la bibliothèque ne fournit pas de symbole fusible simulable, utiliser `R_SER = 1 Ω` et annoter que cela modélise uniquement sa faible résistance en fonctionnement normal : une résistance ne simule pas l'ouverture d'un fusible.

Dans les paramètres de la source, nommer l'instance `V_BAT` et fixer sa valeur DC à 12 V. Pour une sonde, afficher la tension du nœud `V_ADC` par rapport à `GND` (pas une tension différentielle arbitraire). Vérifier l'orientation de D1 avant de lancer : cathode au nœud et anode à la masse. Une Zener montée à l'envers conduirait en direct et ne représenterait pas l'écrêtage voulu.

## 2. Balayage DC

1. Ouvrir les réglages d'analyse et choisir **DC Sweep** (balayage continu).
2. Choisir la source indépendante `V_BAT` comme variable balayée.
3. Sélectionner un balayage linéaire de **0 V** à **22 V**, avec un pas de **0,2 V**.
4. Demander le tracé de la tension `V(V_ADC)` par rapport à `GND`. Ajouter au besoin `V(V_BAT)` pour référence.
5. Lancer la simulation et placer des curseurs aux tensions du tableau ci-dessous. Si le modèle ou l'interface impose une valeur de départ sur le symbole, conserver 12 V pour l'analyse de point de fonctionnement; le DC Sweep remplace cette valeur pendant le balayage.

### Valeurs théoriques attendues

Sans conduction Zener, le rapport nominal est `R2/(R1+R2) = 10/57 ≈ 0,17544`. En tenant compte de `R_SER = 1 Ω`, la tension non écrêtée vaut `V_BAT × 10 kΩ / (47 kΩ + 10 kΩ + 1 Ω)`. La petite résistance série a un effet négligeable aux chiffres présentés. Le tableau donne ces valeurs arrondies; une Zener réelle présente une courbe progressive, et son coude dépend du modèle.

| `V_BAT` | `V_ADC` idéal sans écrêtage | Lecture attendue avec modèle Zener 3,3 V | Interprétation |
|---:|---:|---:|---|
| 10,0 V | 1,754 V | ≈ 1,75 V | Fonctionnement linéaire; valeur de batterie basse de référence |
| 11,5 V | 2,018 V | ≈ 2,02 V | Seuil de délestage logiciel; ce seuil ne déclenche pas la Zener |
| 12,0 V | 2,105 V | ≈ 2,11 V | Point nominal de la source configurée |
| 12,4 V | 2,175 V | ≈ 2,18 V | Seuil de reprise logiciel; ce seuil ne déclenche pas la Zener |
| 14,8 V | 2,596 V | ≈ 2,60 V | Fin de charge indiquée pour le scénario de simulation |
| 18,81 V | 3,300 V | ≈ 3,3 V, entrée au coude Zener | Limite théorique où le diviseur seul atteindrait 3,3 V; tolérances à considérer |
| 22,0 V | 3,860 V | ≈ 3,3–3,6 V selon le modèle et son courant de coude | La Zener écrête; un modèle simplifié peut afficher environ 3,3 V |

Les valeurs 11,5 V et 12,4 V sont des seuils de décision du firmware, pas des seuils de conduction de composants. À 22 V, le courant disponible dans la branche série est seulement de l'ordre de `(22 - 3,3)/57 kΩ ≈ 0,33 mA`; il peut être insuffisant pour maintenir la Zener exactement à sa tension nominale. Il est donc possible que le modèle réel 1N4728A écrête au-dessus de 3,3 V. Observer la courbe et le courant D1, et ne pas interpréter un modèle idéal comme une garantie de protection matérielle. Le calcul 18,81 V correspond au diviseur nominal; il ne rend pas l'ADC sûr en présence de tolérances, transitoires ou défauts.

## 3. Simulation transitoire et filtrage PWM

La constante de temps est déterminée par C1 et la résistance de Thévenin vue depuis `V_ADC`: `R_TH = R1 || R2 ≈ 8,25 kΩ`, donc `τ ≈ 0,825 ms` et la fréquence de coupure du premier ordre vaut environ `193 Hz`. Une ondulation de 1 kHz doit donc être atténuée au nœud ADC.

1. Pour l'analyse transitoire, remplacer temporairement la source DC par une source sinusoïdale ou ajouter une petite source AC en série avec la source DC. Régler l'offset pour que la batterie reste autour de 12 V et l'ondulation à **1 kHz / 0,5 V crête-à-crête** (soit 0,25 V crête). Si EasyEDA propose une source PWL, saisir une sinusoïde équivalente ou utiliser sa source `SINE`.
2. Exemple de paramètres SPICE à adapter à la syntaxe de la bibliothèque : `SINE(12 0.25 1k)`. Conserver la borne négative à `GND` et l'ensemble R_SER–R1–R2/D1/C1.
3. Choisir l'analyse **Transient** sur plusieurs périodes, par exemple de 0 à 10 ms, avec un pas maximal de 10 µs (au moins 100 points par période de 1 ms).
4. Tracer `V(V_BAT)` et `V(V_ADC)`. Comparer la valeur crête-à-crête au nœud ADC avec C1 présent puis désactivé/retiré (faire deux exécutions identiques).
5. Dans le cas linéaire autour de 12 V, l'ondulation d'entrée de 0,5 Vpp devient environ 87,7 mVpp après le diviseur, puis environ **16 mVpp** après le filtre RC idéal à 1 kHz. La Zener ne devrait pas conduire autour de 12 V. Les résultats transitoires SPICE peuvent différer selon les modèles, le pas et le type de source.

## 4. Vérifications avant tout câblage

- Vérifier que la courbe DC est linéaire sous le coude Zener et que le rapport mesuré est proche de 10/57.
- Relever le courant dans D1 et la puissance dissipée dans R1, R2 et D1 aux valeurs hautes du balayage; tenir compte de la faible capacité de courant Zener dans cette topologie.
- Tester le comportement avec la tolérance des résistances et une variante de modèle Zener si la bibliothèque le permet.
- Confirmer les valeurs réelles, le brochage, la polarité et les limites de tension de chaque composant avant les essais sur table. Une simulation de fusible par 1 Ω ne simule pas son déclenchement.
- La breadboard sert aux signaux basse tension uniquement; ne pas y faire circuler le courant de la charge 12 V.

> **Règle de sécurité impérative : ne jamais relier `LOAD-` du régulateur solaire PWM à la masse commune `GND` (`BAT-`).** Certains régulateurs commutent la borne négative LOAD; une liaison directe peut court-circuiter leur étage de commande. Prélever la mesure et l'alimentation de la station directement sur `BAT+` et `BAT-`, et vérifier la documentation du régulateur avant le câblage.
