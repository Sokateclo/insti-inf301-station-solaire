# Cadrage Produit & UX/UI - Station Solaire Intelligente (INF301)

## 1. Vision Produit & Règles Métier (Cadrage PO)
La plateforme web assure la supervision et le pilotage à distance de la Station Solaire Intelligente (INF301). L'utilisateur pilote manuellement l'allumage et l'extinction de la lampe 12 V depuis le site web (100 % manuel), tout en maintenant la sécurité physique de l'ESP32 prioritaire sur tout ordre humain.

Selon la règle de réarmement sécurisé, la lampe reste éteinte (`relais_etat: false`) au démarrage ou après une coupure de protection (batterie basse, surtension ou surchauffe). Elle ne se rallume jamais automatiquement : l'utilisateur doit cliquer volontairement sur **Allumer** une fois le danger écarté.

---

## 2. Backlog Produit : User Stories & Critères d'Acceptation

| ID | User Story | Critères d'Acceptation (Vérifiables) |
| :--- | :--- | :--- |
| **US-01** | **En tant qu'utilisateur**, je veux voir la tension batterie, sa température et l'état de la lampe en temps réel, **afin de** connaître l'état de la station sans me déplacer. | • Tension en Volts avec 2 décimales (ex. `12,64 V`) + barre de jauge (`0-100 %`).<br>• Température en `°C` avec 1 décimale (`31,2 °C`).<br>• Actualisation automatique toutes les 2 s via `GET /api/dashboard`.<br>• Pastille `En ligne` (verte) ou `Hors ligne` (grise si aucune donnée depuis > 10 s). |
| **US-02** | **En tant qu'utilisateur**, je veux allumer ou éteindre la lampe 12 V depuis un bouton sur le site, **afin de** commander la charge à distance. | • Bouton d'action envoyant `{"relais_cible": true}` ou `false` à `POST /api/command`.<br>• État intermédiaire *" Synchronisation... "* pendant la transmission (jusqu'à 2 s) pour éviter les doubles clics.<br>• Le voyant ne passe à `ALLUMÉE` que lorsque l'ESP32 confirme `"relais_etat": true`. |
| **US-03** | **En tant que responsable matériel**, je veux que l'allumage soit bloqué en cas de danger batterie, **afin d'**éviter toute destruction du matériel. | • Si `verrouillage_securite == true` (batterie <= 11,50 V, attente réarmement < 12,40 V, tension > 15,00 V ou température > 45,0 °C), le bouton **Allumer** est désactivé avec cadenas et explication. |
| **US-04** | **En tant qu'utilisateur**, je veux consulter un graphique d'évolution de la tension et de la température, **afin de** visualiser la charge solaire dans le temps. | • Courbe linéaire double axe alimentée par `historique[]`, mise à jour en continu sans rechargement de page. |
| **US-05** | **En tant qu'étudiant du groupe**, je veux exporter les mesures en fichier `.csv` en un clic, **afin d'**exploiter les courbes dans le rapport INF301. | • Bouton `Exporter CSV` déclenchant `GET /api/export.csv` avec les colonnes `Heure;Tension_V;Temperature_C;Relais;Regime`. |

---

## 3. Matrice des États d'Écran & Cas Limites

| Situation | Condition JSON | Bandeau d'alerte (Haut) | État du bouton de commande |
| :--- | :--- | :--- | :--- |
| **1. Repos / Normal** | `en_ligne: true`, `regime: "NORMAL"`, `alerte: null` | Masqué | **Actif** - *" Allumer la lampe "* ou *" Éteindre la lampe "*. |
| **2. Charge Solaire** | `en_ligne: true`, `regime: "CHARGE_SOLAIRE"`, `alerte: null` | Badge bleu/ambre : *" Charge solaire active (13,2-15,0 V) "* | **Actif** - Fonctionnement normal. |
| **3. Attente confirmation** | Clic effectué, attente retour ESP32 (< 2 s) | Masqué | **Temporairement grisé** - *" Envoi de l'ordre à l'ESP32... "*. |
| **4. Batterie déchargée** | `alerte: "BATTERIE_FAIBLE"` (<= 11,50 V), `verrouillage_securite: true` | **Bandeau Rouge :** *" Délestage bas : batterie critique (<= 11,50 V). "* | **Verrouillé (cadenas)** - *" Bloqué : rechargez jusqu'à 12,40 V. "* |
| **5. Zone tampon hystérésis** | `regime: "ATTENTE_REARMEMENT"` (11,51-12,39 V), `verrouillage_securite: true` | **Bandeau Ambre :** *" Récupération : seuil de réarmement à 12,40 V. "* | **Verrouillé (cadenas)** - *" Bloqué jusqu'à 12,40 V. "* |
| **6. Surtension / Surchauffe** | `alerte: "SURTENSION"` (> 15,0 V) ou `"SURCHAUFFE"` (> 45 °C) | **Bandeau Rouge :** *" DANGER : Surtension / Surchauffe détectée ! "* | **Verrouillé (cadenas)** - *" Commande bloquée par sécurité matérielle. "* |
| **7. Station Hors Ligne** | `en_ligne: false` (aucun signal depuis > 10 s) | **Bandeau Gris :** *" Station ESP32 hors ligne "* | **Grisé** - *" Commande indisponible (ESP32 déconnecté). "* |

---

## 4. Design System & Micro-copy

### Codes Couleurs Sémantiques
La palette repose sur un fond de page `#F8FAFC`, des cartes `#FFFFFF`, des bordures `#E2E8F0` et un texte principal `#0F172A`.

Les états normaux, la connexion en ligne et la lampe allumée utilisent le vert `#10B981` (fond `#D1FAE5`, texte `#065F46`). La charge solaire et la zone tampon emploient le bleu `#0284C7` (fond `#E0F2FE`) et l'ambre `#F59E0B` (fond `#FEF3C7`). Les dangers et alertes critiques sont signalés en rouge `#DC2626` (fond `#FEE2E2`, texte `#991B1B`). Enfin, l'état lampe éteinte et le mode hors ligne utilisent le gris neutre `#64748B` (fond `#F1F5F9`).

### Dictionnaire de Micro-copy (JSON -> Libellé affiché)
- `"DELESTAGE_BAS"` -> **Batterie critique (Coupure auto)**
- `"ATTENTE_REARMEMENT"` -> **Recharge en cours (Attente 12,40 V)**
- `"NORMAL"` -> **Tension nominale (OK)**
- `"CHARGE_SOLAIRE"` -> **Charge solaire active**
- `"SURTENSION"` -> **Alerte surtension (> 15,0 V)**
- `"relais_etat": true` -> **Lampe ALLUMÉE (ON)**
- `"relais_etat": false` -> **Lampe ÉTEINTE (OFF)**

## 5. Zoning

### En-tête fixe
- L'en-tête de la station reste fixe en haut de l'écran sur mobile comme sur desktop et conserve le même alignement sur les cinq états.
- À gauche : badge énergie carré arrondi (36 × 36 px, rayon 10 px, fond ambre `#FEF3C7` ou bleu `#E0F2FE`) avec icône vectorielle soleil/énergie, puis le titre **" Station Solaire Intelligente "** et le sous-titre **" INSTI Lokossa • Projet INF301 "**.
- À droite : pastille de connexion ESP32, verte en ligne ou grise hors ligne.

### Ordre des contenus
- États sans alerte : en-tête fixe, puis cartes de mesures, commande manuelle et historique.
- Délestage verrouillé et hors ligne : en-tête fixe en première position, bandeau d'alerte en deuxième position juste dessous, puis mesures et commande. Le bandeau ne remplace jamais l'en-tête.
- Desktop : en-tête au-dessus d'une grille deux colonnes (mesures/commande à gauche, historique et export CSV à droite).
