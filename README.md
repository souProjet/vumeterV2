# Vu-mètre LED V2 — Pilier lumineux 2D réactif au son & Wi-Fi

![Vu-mètre LED V2 — Vue produit](docs/assets/hero_vumeter.png)

Projet **DIY open-source** d'un pilier lumineux vertical réactif au son (4 colonnes × 17 LEDs = 68 LEDs WS2812B derrière un diffuseur PLA blanc imprimé en 3D), piloté par un **NodeMCU (ESP8266)** ou un **ESP32**, avec **32 effets**, **interface web embarquée**, **mise à jour OTA sans fil** et **synchronisation multi-modules UDP**.

Le code et la CAO ont été pensés pour être **100 % modulaires** : tu peux réutiliser le projet tel quel ou l'adapter facilement à ta propre carte, tes propres rubans LED (1D, 2D zigzag, WS2812B, WS2815, SK6812…), ton micro ou ton propre boîtier.

---

## Démo vidéo

[![Voir la fabrication et la démo sur Instagram](docs/assets/demo_video_preview.png)](https://www.instagram.com/p/Dg2fDRiOcHE/)

---

## Sommaire

- [Démo vidéo](#démo-vidéo)
- [Interface web embarquée](#interface-web-embarquée)
- [Architecture modulaire](#architecture-modulaire)
- [Fonctionnalités clés](#fonctionnalités-clés)
- [Structure du dépôt](#structure-du-dépôt)
- [Liste des composants (BOM)](#liste-des-composants-bom)
- [Démarrage rapide](#démarrage-rapide)
- [Catalogue des 32 effets](#catalogue-des-32-effets)
- [Guides détaillés](#guides-détaillés)
- [Licence](#licence)

---

## Interface web embarquée

![Aperçu de l'interface web embarquée (onglets Son et Déco)](docs/assets/webui_preview.png)

> Pilotage complet depuis mobile ou PC sur `http://vumeter.local/` — zéro dépendance externe, sauvegarde automatique en EEPROM et calibration micro en un clic. Voir [docs/WEB_UI_AND_OTA.md](docs/WEB_UI_AND_OTA.md).

---

## Architecture modulaire

![Architecture modulaire du projet](docs/assets/schema_architecture.png)

Toute la configuration matérielle (broches GPIO, nombre de lignes/colonnes, activation WS2815, puissance max) est centralisée dans **`code/led_layout.h`**, et le mapping physique (zigzag, colonnes inversées, ligne 1D) est isolé dans **`code/layout_map.cpp`**.

---

## Fonctionnalités clés

- **3 profils intégrés** :
  - **Son (16 effets)** : réactifs en temps réel au micro avec plancher de bruit adaptatif, AGC doux et détection de beats.
  - **Déco (16 effets)** : ambiances fluides (cheminée, aurore boréale, lampe à lave, hélice ADN, pluie d'orage…).
  - **Démo (playlist 12 étapes)** : enchaîne automatiquement les 9 effets audio les plus dynamiques + 3 effets déco phares.
- **Rendu haute qualité** : interpolation sub-pixel (`×16`), timing indépendant du framerate (`dt`), correction gamma perceptuelle (`gamma8`) et limiteur de courant FastLED.
- **Calibration micro automatique** au démarrage + réglage fin en direct depuis le navigateur (plafond d'entrée, sensibilité beat).
- **Interface web embarquée (SPA)** sans dépendance externe : accessible via `http://vumeter.local/` ou l'IP locale, sauvegarde automatique en EEPROM.
- **Flash sans fil (OTA)** via `ArduinoOTA` + scripts prêts à l'emploi.
- **Multi-modules en symbiose (optionnel)** : synchronisation temps réel via broadcast **UDP** (`sync_udp.cpp`) pour piloter un second module **ESP32 + WS2815 (12 V)** (`code_esp32_ws2815/`).
- **CAO 3D complète & paramétrique** : fichiers `.stl`, sources `.FCStd` (FreeCAD) et script Python pour générer un diffuseur sur-mesure à tes dimensions.

---

## Structure du dépôt

```text
vumeterV2/
├── code/                       # Firmware principal (NodeMCU ESP8266 ou ESP32)
│   ├── code.ino                # Boucle principale, audio, boutons, calibration
│   ├── led_layout.h            # ★ Point d'adaptation unique (GPIO, dimensions LED)
│   ├── layout_map.cpp/.h       # Mapping logique (x, y) -> index physique (zigzag)
│   ├── modes_extended.cpp/.h   # Moteur des 32 effets (16 Son + 16 Déco)
│   ├── app_state.cpp/.h        # État global, noms d'effets, playlist Démo
│   ├── web_control.cpp/.h      # Serveur HTTP (/state, /set), mDNS, OTA, EEPROM
│   ├── web_index.cpp/.h        # Interface web embarquée (HTML/CSS/JS + SVG)
│   ├── sync_udp.cpp/.h         # Synchronisation réseau multi-modules (UDP)
│   ├── wifi_config.example.h   # Modèle Wi-Fi / OTA (à copier en wifi_config.h)
│   └── upload_ota*.sh          # Scripts de compilation & flash USB / OTA
├── code_esp32_ws2815/          # Firmware compagnon optionnel (ESP32 + WS2815 12V + MAX9814)
├── cad/
│   ├── stl/                    # Pièces prêtes à imprimer (diffuseurs, boîtier, caches)
│   ├── freecad/                # Fichiers sources modifiables (.FCStd)
│   └── scripts/                # Générateur Python paramétrique de diffuseur STL
├── docs/
│   ├── WIRING.md               # Schémas de câblage détaillés (ESP8266 & ESP32)
│   ├── ADAPTATION.md           # Adapter le projet à ton électronique / tes LEDs
│   ├── 3D_PRINTING.md          # Pièces 3D, diffuseur PLA 0,8 mm & réglages slicer
│   ├── WEB_UI_AND_OTA.md       # Interface web, API HTTP, UDP sync & flash OTA
│   └── assets/                 # Photos, schémas de câblage et rendus 3D
├── experiments/                # Archive des prototypes et tests initiaux
├── .gitignore
└── LICENSE
```

---

## Liste des composants (BOM)

### Configuration de référence (Pilier principal)

| Composant | Référence utilisée | Alternatives compatibles |
| :--- | :--- | :--- |
| Microcontrôleur | **NodeMCU V3 (ESP8266)** | ESP32 DevKit, Wemos D1 Mini |
| Rubans LED | **WS2812B 5V — 60 LED/m** (4 × 17 = 68 LEDs) | SK6812, WS2813, matrice 2D ou ruban 1D |
| Microphone | Module micro analogique (`A0`) | **MAX9814** (recommandé), **MAX4466**, KY-037 |
| Alimentation | **5V DC / 4A à 6A** | Toute alim 5V régulée dimensionnée à `~60 mA × nb LEDs` |
| Protection data | Résistance **330 Ω – 470 Ω** | + condensateur 1000 µF 10V sur le 5V (optionnel) |
| Commandes | **2 boutons poussoirs NO** (optionnels) | Pilotage 100 % Wi-Fi possible sans boutons |
| Structure | Planche bois `40 × 10 mm` + **PLA blanc** (diffuseur) | Profilé aluminium + diffuseur opale |

### Module compagnon optionnel (`code_esp32_ws2815/`)

- **ESP32 DevKit** + **Ruban WS2815 (12V)** + **Micro MAX9814** + **Alim 12V** + **Convertisseur Buck 12V → 5V** pour l'ESP32.

> Pour les quantités exactes, sections de câbles, visserie, filament PLA, outillage et budgets estimatifs, consulte la **[Liste complète des composants (`docs/BOM.md`)](docs/BOM.md)**.

---

## Démarrage rapide

### 1. Prérequis logiciels

- [Arduino IDE](https://www.arduino.cc/en/software) ou [`arduino-cli`](https://arduino.github.io/arduino-cli/)
- Core carte **ESP8266** (`esp8266:esp8266`) ou **ESP32** (`esp32:esp32`)
- Librairie **FastLED** (`3.6+`)

### 2. Configurer le Wi-Fi (sans jamais exposer tes identifiants)

```bash
cp code/wifi_config.example.h code/wifi_config.h
```

Édite `code/wifi_config.h` avec ton `WIFI_SSID`, ton `WIFI_PASS` et ton `OTA_PASSWORD` *(ce fichier est ignoré par `.gitignore`)*.

### 3. Adapter le matériel (si besoin)

Ouvre [`code/led_layout.h`](code/led_layout.h) pour vérifier ou modifier :
- Les broches (`PIN_WS2812`, `MIC_PIN`, `VUMETER_BTN1`, `VUMETER_BTN2`)
- La géométrie (`NUM_ROWS`, `NUM_COLS`)
- L'option WS2815 (`ENABLE_WS2815`)

### 4. Compiler et flasher

**Premier flash en USB** (depuis Arduino IDE ou `arduino-cli`) :
- Carte : `NodeMCU 1.0 (ESP-12E Module)` (ou `ESP32 Dev Module` avec `Partition Scheme: Minimal SPIFFS` pour l'OTA).
- Ouvre ensuite `http://vumeter.local/` (ou l'IP affichée dans le moniteur série à `115200 bauds`).

**Mises à jour suivantes en Wi-Fi (OTA)** :
```bash
./code/upload_ota.sh vumeter.local
```

---

## Catalogue des 32 effets

| # | Profil **Son** (16 effets audio-réactifs) | Profil **Déco** (16 ambiances) |
| :-: | :--- | :--- |
| 0 | VU classique | Lueur de chevet |
| 1 | VU symétrique | Cheminée |
| 2 | VU 4 colonnes | Aurore boréale |
| 3 | Ondes verticales | Océan calme |
| 4 | Ondes + étincelles | Coucher de soleil |
| 5 | Pulse 2D | Lucioles |
| 6 | Flamme audio | Lampe à lave |
| 7 | Cascade audio | Spectre lent |
| 8 | Scanner | Pluie d'orage |
| 9 | Aurore audio | Pluie Matrix |
| 10 | Éclairs doux | Hélice ADN |
| 11 | Égaliseur 4 bandes | Nébuleuse |
| 12 | Spirale audio | Flamme plasma |
| 13 | Comètes audio | Forêt enchantée |
| 14 | Matrix audio | Respiration Zen |
| 15 | Artifice audio | Feux d'artifice |

---

## Guides détaillés

| Guide | Contenu |
| :--- | :--- |
| [**Liste des composants (BOM)**](docs/BOM.md) | Composants détaillés, quantités, spécifications, quincaillerie, outillage et budgets |
| [**Câblage & Alimentation**](docs/WIRING.md) | Schémas visuels NodeMCU (5V) & ESP32 WS2815 (12V), broches, masses communes et sécurité |
| [**Adapter à ton projet**](docs/ADAPTATION.md) | Changer de carte, de ruban LED, de topologie (1D/2D/zigzag), de micro ou ajouter tes propres effets |
| [**Impression 3D & Diffuseur**](docs/3D_PRINTING.md) | Pièces STL/FreeCAD, diffuseur PLA 0,8 mm sans points visibles, réglages Cura & script paramétrique |
| [**Interface Web, API & OTA**](docs/WEB_UI_AND_OTA.md) | Prise en main de la Web UI, endpoints HTTP, calibration micro, sync UDP et flash OTA |

---

## Licence

Ce projet est distribué sous licence **MIT** — libre à toi de le copier, le modifier et l'adapter à tes propres créations DIY. Voir [`LICENSE`](LICENSE).
