# Liste complète des composants (BOM)

Ce guide recense tout le matériel nécessaire pour reproduire le projet à l'identique — ou l'adapter à ta variante préférée (NodeMCU 5V, ESP32 tout-en-un ou module compagnon WS2815 12V).

> Les prix indiqués sont des ordres de grandeur (AliExpress / Amazon / magasin de bricolage).

---

## 1. Pilier principal (Configuration de référence — ~25 à 35 €)

| Catégorie | Composant | Qté | Spécifications importantes | Prix est. |
| :--- | :--- | :-: | :--- | :---: |
| **Microcontrôleur** | **NodeMCU V3 (ESP8266)** | 1 | ESP-12E, USB CH340/CP2102 *(alternative : Wemos D1 Mini ou ESP32 DevKit)* | 3–6 € |
| **LEDs** | **Ruban WS2812B 5V (60 LED/m)** | ~1,2 m | 4 colonnes × 17 LEDs = **68 LEDs** (IP30 non-étanche conseillé pour un meilleur refroidissement) | 6–10 € |
| **Microphone** | **Module micro analogique** | 1 | **MAX9814** (recommandé, AGC intégré) ou **MAX4466** ou **KY-037** (`3,3 V`) | 2–5 € |
| **Alimentation** | **Bloc secteur 5V DC** | 1 | **5V / 4A à 6A** (connecteur jack DC `5,5×2,1 mm` + embase femelle) | 8–12 € |
| **Protection** | **Résistance 330 Ω ou 470 Ω** | 1 | 1/4 W, en série sur la ligne `DATA` (`D8` → `DIN`) | < 0,10 € |
| **Protection** | **Condensateur électrolytique** *(opt.)* | 1 | `1000 µF` / `10 V` (ou `16 V`) entre `+5V` et `GND` à l'entrée des rubans | 0,50 € |
| **Commandes** | **Boutons poussoirs NO** *(opt.)* | 2 | Momentanés (Normalement Ouvert), pour changer de mode / profil sans téléphone | 1 € |
| **Câblage** | **Fil souple 18–20 AWG** (alim) + **22–26 AWG** (data) | ~2 m | Section suffisante pour limiter la chute de tension sur le `+5V`/`GND` | 2 € |

---

## 2. Structure bois, impression 3D & quincaillerie (~10 à 15 €)

| Élément | Détails | Qté | Notes |
| :--- | :--- | :-: | :--- |
| **Tasseau / planche bois** | Largeur **40 mm** × épaisseur **10 mm**, hauteur **~100–110 cm** | 1 | Support rigide sur lequel sont collés les 4 rubans côte à côte |
| **Base bois** | Socle avec cavité pour loger le NodeMCU, les fils et la façade de contrôle | 1 | Adaptable selon ton meuble / coin de pièce |
| **Filament PLA blanc** | **PLA blanc standard** (1,75 mm) | ~150–250 g | Pour le diffuseur `0,8 mm`, le panneau de contrôle et les caches câbles |
| **Vis à bois** | Petites vis tête fraisée `M3 × 10–12 mm` | 4–6 | Fixation du panneau de contrôle 3D sur la base bois |
| **Gaine thermo / connecteurs JST** | JST-SM 3 broches (optionnel) | 1 lot | Pratique pour démonter le pilier sans dessouder |

---

## 3. Module compagnon optionnel — ESP32 + WS2815 12V (`code_esp32_ws2815/`)

À ajouter uniquement si tu veux étendre le système avec des bandeaux **WS2815 en 12V** synchronisés en UDP :

| Composant | Qté | Spécifications importantes | Prix est. |
| :--- | :-: | :--- | :---: |
| **ESP32 DevKit (30 ou 38 broches)** | 1 | Wi-Fi + ADC1 (`GPIO 34`) | 5–8 € |
| **Ruban WS2815 12V** | 1 | 60 LED/m (82 LEDs dans la config d'origine : 29 gauche + 53 droite) | 12–18 € |
| **Micro MAX9814** | 1 | Alimenté en `3,3 V`, sortie sur `GPIO 34` | 3–5 € |
| **Alimentation 12V DC** | 1 | **12V / 3A à 5A** selon longueur totale | 10–15 € |
| **Convertisseur Buck 12V → 5V** | 1 | Type `LM2596` ou `MP1584` (réglé à **5,0 V** avant branchement sur l'ESP32 !) | 2–3 € |
| **Résistance 330 Ω** | 1 | En série sur `GPIO 17 (TX2)` → `DI` du ruban WS2815 | < 0,10 € |

---

## 4. Outillage recommandé

- Fer à souder + étain (soudures des ponts zigzag entre les 4 rubans WS2812B)
- Pince à dénuder / pince coupante
- Multimètre *(indispensable pour vérifier le `5,0 V` en sortie d'un convertisseur Buck et la continuité des masses `GND`)*
- Imprimante 3D FDM (buse `0,4 mm`, plateau ≥ `180 mm` pour imprimer le diffuseur par segments)
- Câble **USB-Data** (attention : certains câbles de charge ne transmettent pas les données pour le premier flash)
