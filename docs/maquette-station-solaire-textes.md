# Maquette solaire : inventaire et copie prête à coller

Source relue : docs/maquette-station-solaire.png (planche de tokens et cinq écrans). Les libellés sont regroupés par écran. Les formulations proposées respectent les règles métier et ont été passées dans ctx.clean_text. Les valeurs, couleurs et graduations restent inchangées.

## 00 - Design Tokens

Titre : Station Solaire INF301 - Design Tokens

Surfaces : page #F8FAFC, surface #FFFFFF, border #E2E8F0, text #0F172A, muted #64748B.

Énergie et état : green #10B981, greenBg #D1FAE5, greenText #065F46, blue #0284C7, blueBg #E0F2FE.

Sécurité : amber #F59E0B, amberBg #FEF3C7, red #DC2626, redBg #FEE2E2, redText #991B1B, grayBg #F1F5F9.

Échantillons typo : heading/page, Station Solaire; body/default, Température normale; metric/large, 12,64 V.

Espacements et arrondis : Échelle d'espacement : 8, 12, 16 et 24 px. Cartes : rayon de 12 px, espacement de 16 px.

## En-tête commun aux écrans 01 à 05

Titre : Station Solaire Intelligente 
Sous-titre : INSTI Lokossa • Projet INF301 
État connecté : ESP32 connecté 
État hors ligne : Hors ligne

## 01 - Mobile Nominal

Tension batterie : NORMAL; 12,64 V; Tension normale; 78 %. 
Température : 31,2 °C; NORMAL; Température normale. 
Commande de la lampe : Lampe allumée; Commande manuelle. La protection de l'ESP32 reste prioritaire.; bouton Éteindre la lampe. 
Historique des mesures : Aujourd'hui; Tension (V); Température (°C). 
Graduations : 15 V, 14 V, 13 V, 12 V, 11 V; 50°, 40°, 30°, 20°; 08:00, 10:00, 12:00, 14:00, 16:00. 
Export : Télécharger le CSV. 
Note de sécurité : Après une coupure, rallumez la lampe manuellement. Seuil de coupure : 11,50 V.

## 02 - Desktop Complet

Tension batterie : NORMAL; 12,64 V; Tension normale; 78 %. 
Température : 31,2 °C; NORMAL; Température normale. 
Commande de la lampe : Lampe allumée; Commande manuelle. La protection de l'ESP32 reste prioritaire.; bouton Éteindre la lampe. 
Message de sécurité : La protection de l'ESP32 reste prioritaire. Les commandes restent manuelles. 
Historique des mesures : Aujourd'hui; Tension (V); Température (°C). 
Graduations : 15 V, 14 V, 13 V, 12 V, 11 V; 50°, 40°, 30°, 20°; 08:00, 10:00, 12:00, 14:00, 16:00. 
Export : Télécharger le CSV.

## 03 - Mobile Charge Solaire

Tension batterie : CHARGE SOLAIRE; 14,15 V; La batterie se recharge au soleil (13,2 à 15,0 V). 
Température : 31,2 °C; NORMAL; Température normale. 
Commande de la lampe : Lampe éteinte; Commande manuelle. La protection de l'ESP32 reste prioritaire.; bouton Allumer la lampe. 
Historique des mesures : Tension (V); Température (°C). 
Export : Télécharger le CSV.

## 04 - Mobile Délestage Verrouillé

Bandeau : Batterie critique : 11,42 V. La charge est coupée sous 11,50 V. 
Tension batterie : CRITIQUE; 11,42 V; Batterie protégée. Charge coupée. 
Température : 31,2 °C; NORMAL; Température normale. 
Commande de la lampe : Lampe éteinte; Commande manuelle. La protection de l'ESP32 reste prioritaire. 
Bouton verrouillé : Allumage indisponible. Rechargez la batterie à 12,40 V. 
Note de sécurité : À 12,40 V, vous pourrez rallumer la lampe manuellement. 
Historique des mesures : Tension (V); Température (°C). 
Export : Télécharger le CSV.

## 05 - Mobile Hors Ligne

Bandeau : Station hors ligne. Dernière mesure reçue il y a 45 s. 
Tension batterie : -- V; Hors ligne; Mesure indisponible. 
Température : -- °C; INDISPONIBLE; Température indisponible. 
Commande de la lampe : Lampe éteinte; Commande manuelle. La protection de l'ESP32 reste prioritaire. 
Bouton indisponible : Commande indisponible (ESP32 déconnecté). 
Historique des mesures : Tension (V); Température (°C). 
Export : Télécharger le CSV.

## Modifications de formulation à reporter dans Figma

- Station Solaire INF301 - Design Tokens -> Station Solaire INF301 - Design Tokens
- Aujourd'hui -> Aujourd'hui
- Charge solaire active (13,2-15,0 V) -> La batterie se recharge au soleil (13,2 à 15,0 V).
- Lampe ALLUMÉE (ON) -> Lampe allumée
- Lampe ÉTEINTE (OFF) -> Lampe éteinte
- Commande de charge -> Commande de la lampe
- Pilotage manuel · protection ESP32 prioritaire / Pilotage manuel · sécurité ESP32 prioritaire -> Commande manuelle. La protection de l'ESP32 reste prioritaire.
- Tension nominale (OK) -> Tension normale
- État thermique : Normal -> Température normale
- Éteindre la lampe (OFF) -> Éteindre la lampe
- Allumer la lampe (ON) -> Allumer la lampe
- Télécharger .CSV -> Télécharger le CSV
- Aucun rallumage automatique · seuil sécurité : 11,50 V -> Après une coupure, rallumez la lampe manuellement. Seuil de coupure : 11,50 V.
- Sécurité matérielle active · les ordres restent manuels -> La protection de l'ESP32 reste prioritaire. Les commandes restent manuelles.
- Délestage bas : batterie critique (11,42 V <= 11,50 V). Charge coupée. -> Batterie critique : 11,42 V. La charge est coupée sous 11,50 V.
- Batterie critique (Coupure auto) -> Batterie protégée. Charge coupée.
- Allumage bloqué : rechargez jusqu'à 12,40 V -> Allumage indisponible. Rechargez la batterie à 12,40 V.
- Le relais reste éteint jusqu'au réarmement sécurisé. -> À 12,40 V, vous pourrez rallumer la lampe manuellement.
- Station ESP32 hors ligne - Dernière mesure il y a 45 s -> Station hors ligne. Dernière mesure reçue il y a 45 s.
- - - V -> -- V
- - °C -> -- °C

Les autres textes visibles restent identiques à ceux listés dans la section de chaque écran. Les icônes vectorielles ne sont pas des textes à nettoyer. Le dépôt contient aussi une interface dans frontend/index.html, mais son contenu et son architecture diffèrent de la maquette Figma; je ne l'ai donc pas modifiée.
