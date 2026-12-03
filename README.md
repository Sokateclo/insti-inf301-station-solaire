# Station solaire — contrôle et supervision à distance

Projet académique de conception d'une station embarquée pour le contrôle d'une installation photovoltaïque autonome : mesure de la tension d'une batterie 12 V, affichage local, supervision web et délestage d'une charge de test en cas de tension basse.

Le projet est réalisé dans le cadre de l'**UE INF301 — Informatique Industrielle**, à l'**INSTI-Lokossa / UNSTIM**, filière **Génie Électrique et Informatique (GEI2IT), Semestre 3**, année académique **2026-2027**. Enseignant : **Ing. Quentin S. CHOUKPIN**. Thème 10, équipe de cinq étudiants.

Le cahier des charges complet est disponible dans [docs/CAHIER_DES_CHARGES.md](docs/CAHIER_DES_CHARGES.md).

## Vue d'ensemble

L'ESP32 acquiert la tension batterie via un pont diviseur protégé, actualise un écran LCD 16×2 I2C, commande un relais de charge et sert une interface web. La connectivité prévoit un mode Wi-Fi Station et un point d'accès de secours `Station_Solaire_INSTI`. La protection déleste la charge à **V_bat ≤ 11,5 V**, puis n'autorise le réarmement qu'à **V_bat ≥ 12,4 V**. Une alerte signale une tension supérieure à **15,0 V**.

## Arborescence du dépôt

```text
.
├── docs/
│   └── CAHIER_DES_CHARGES.md
├── hardware/
│   └── .gitkeep
├── simulation_wokwi/
│   └── .gitkeep
├── firmware/
│   └── station_solaire/
│       └── .gitkeep
├── web_ui/
│   └── .gitkeep
└── README.md
```

Les fichiers applicatifs seront ajoutés dans les dossiers correspondants au fil des lots et de l'avancement du projet.

## Brochage ESP32

| Fonction | ESP32 | Connexion |
|---|---|---|
| Mesure tension | GPIO 34 (ADC1_CH6) | Nœud du pont R1=47 kΩ / R2=10 kΩ |
| Commande du relais | GPIO 26 | Entrée du module relais 5 V optocouplé |
| I2C SDA | GPIO 21 | LCD 16×2 avec interface PCF8574 |
| I2C SCL | GPIO 22 | LCD 16×2 avec interface PCF8574 |
| Alimentation | VIN | 5 V issu du convertisseur Buck 12 V → 5 V |
| Masse | GND | Référence commune reliée à BAT- |

> **Sécurité :** ne pas relier LOAD- d'un régulateur PWM à la masse commune GND (BAT-). Raccorder la mesure et l'alimentation directement à BAT+ et BAT- ; vérifier la documentation du régulateur avant câblage.

## Démarrage rapide des simulations

### EasyEDA / Proteus — étage analogique

1. Reconstituer le pont diviseur (47 kΩ / 10 kΩ), la Zener 3,3 V et le condensateur 100 nF.
2. Effectuer un balayage DC de 0 à 22 V côté batterie.
3. Vérifier la linéarité de la mesure et l'écrêtage autour de 3,3 V au nœud ADC.
4. Examiner les courants et puissances des composants, puis confronter les résultats aux caractéristiques réelles.

### Wokwi — système embarqué

1. Créer un projet de simulation ESP32 et ajouter un potentiomètre sur GPIO 34, un LCD I2C, un relais et le Wi-Fi.
2. Utiliser le potentiomètre pour simuler les variations de tension batterie.
3. Vérifier les affichages, états et alertes, notamment le délestage à 11,5 V et le réarmement à 12,4 V.
4. Contrôler la disponibilité des données et commandes HTTP/API ainsi que les interactions de l'interface web.

Les modèles de simulation et fichiers de montage seront placés dans `simulation_wokwi/` et `hardware/` lorsqu'ils seront produits.

## Collaboration Git — équipe de 5

### Branches

- `main` : version stable, prête à être présentée.
- `develop` : branche d'intégration des lots.
- `feat/lot1-hardware` : schémas, dimensionnement et documentation de câblage.
- `feat/lot2-firmware` : acquisition, protections et service embarqué ESP32.
- `feat/lot3-web-ui` : interface web de supervision.

### Flux de travail

1. Partir de `develop` et travailler dans la branche du lot concerné.
2. Faire des commits ciblés avec des messages descriptifs ; ne pas inclure de fichiers générés ou temporaires inutiles.
3. Ouvrir une Pull Request de la branche `feat/...` vers `develop`, avec résumé, captures ou résultats de simulation et points à vérifier.
4. Faire relire et valider les changements par au moins un autre membre avant fusion.
5. Intégrer les lots dans `develop`, puis promouvoir une version validée vers `main` par Pull Request.
6. Résoudre les conflits avec les responsables des lots concernés et conserver les seuils, brochages et contrats d'API documentés à jour.

Dépôt : [github.com/Sokateclo/insti-inf301-station-solaire](https://github.com/Sokateclo/insti-inf301-station-solaire.git)
