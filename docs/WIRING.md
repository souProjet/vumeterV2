# Guide de câblage & alimentation

Ce guide couvre les deux architectures matérielles prêtes à l'emploi dans ce dépôt :
1. **Pilier principal** : NodeMCU V3 (ESP8266) + WS2812B (5V) — *firmware `code/`*
2. **Module compagnon (optionnel)** : ESP32 + WS2815 (12V) + MAX9814 — *firmware `code_esp32_ws2815/`*

> **Règle d'or en électronique LED** : toutes les masses (**GND**) — alimentation LED, microcontrôleur, micro et boutons — doivent impérativement être reliées entre elles.

---

## 1. Pilier principal — NodeMCU V3 (ESP8266) + WS2812B (5V)

![Schéma de câblage NodeMCU V3 + WS2812B](assets/schema_cablage_nodemcu.png)

### Tableau des connexions

| Fonction | Broche NodeMCU | GPIO | Connexion périphérique | Notes |
| :--- | :--- | :---: | :--- | :--- |
| Data WS2812 | **D8** | `GPIO 15` | `DIN` du 1er ruban | Résistance **330 Ω – 470 Ω** en série recommandée |
| Micro (signal) | **A0** | `A0` | `OUT` / `AO` du module micro | Entrée ADC 0–3,3 V sur NodeMCU |
| Micro (alim) | **3V3** | — | `VCC` / `VDD` du micro | **Toujours en 3,3 V** (jamais 5 V sur `A0`) |
| Bouton 1 (Mode) | **D7** | `GPIO 13` | Bouton NO → `GND` | `INPUT_PULLUP` interne actif |
| Bouton 2 (Profil) | **D4** | `GPIO 2` | Bouton NO → `GND` | Ne pas maintenir appuyé au boot |
| Alimentation | **VIN** | — | `+5 V` de l'alimentation externe | **5 V maximum !** Jamais 12 V |
| Masse | **GND** | — | `GND` alim + LEDs + micro + boutons | Masse commune obligatoire |

### Topologie du pilier (4 colonnes × 17 LEDs en zigzag)

Les 4 rubans de 17 LEDs (60 LED/m) sont collés côte à côte verticalement et câblés en **serpentin (zigzag)** depuis le coin **bas-gauche** :

```text
  Col 0 (↑)    Col 1 (↓)    Col 2 (↑)    Col 3 (↓)
   LED 16 ────► LED 17       LED 50 ────► LED 51
     ▲            │            ▲            │
     │            ▼            │            ▼
   LED 0        LED 33 ────► LED 34       LED 67
   ▲
  DIN (D8)
```

> Si ton montage utilise un câblage différent (toutes les colonnes dans le même sens, zigzag horizontal ou simple ruban 1D), voir [`ADAPTATION.md`](ADAPTATION.md#2-adapter-la-topologie-des-leds).

---

## 2. Option tout-en-un sur ESP32 (`code/`)

Le firmware principal `code/` compile aussi nativement pour **ESP32**. Le mapping par défaut dans `code/led_layout.h` est :

| Fonction | GPIO ESP32 | Connexion |
| :--- | :---: | :--- |
| Data WS2812 (pilier) | `GPIO 5` | `DIN` pilier WS2812B (5V) |
| Data WS2815 (bandeaux) | `GPIO 17` (`TX2`) | `DI` ruban WS2815 (12V) si `ENABLE_WS2815 = 1` |
| Micro analogique | `GPIO 34` | `OUT` micro (`ADC1`, compatible Wi-Fi) |
| Bouton 1 (Mode) | `GPIO 13` | NO → `GND` |
| Bouton 2 (Profil) | `GPIO 27` | NO → `GND` |

> **Important sur ESP32** : utilise toujours une broche **ADC1** (`GPIO 32` à `39`) pour le micro — les broches **ADC2** ne fonctionnent pas quand le Wi-Fi est actif.

---

## 3. Module compagnon — ESP32 + WS2815 (12V) + MAX9814

![Schéma de câblage ESP32 + WS2815 + MAX9814](assets/schema_cablage_esp32_ws2815.png)

Ce module optionnel (`code_esp32_ws2815/`) pilote des bandeaux **WS2815 en 12V** avec son propre micro **MAX9814** et peut se synchroniser automatiquement avec le pilier principal en UDP.

### Points critiques WS2815 (12V)

1. **Ne jamais brancher le 12V sur la broche `VIN` de l'ESP32** : le régulateur linéaire `AMS1117` de la carte surchauffe et grille rapidement. Utilise un **convertisseur Buck (step-down) 12V → 5V** ou un bloc USB 5V dédié pour l'ESP32.
2. **Broche `BI` (Backup In)** : sur le tout premier pixel d'un ruban WS2815, relie **`BI` à `GND`** (ou à `DI`) pour garantir le démarrage du protocole de secours.
3. **Masse commune** : relie le `GND` de l'alimentation 12V au `GND` de l'ESP32.
4. **Micro MAX9814** :
   - `VDD` → `3V3`, `GND` → `GND`, `OUT` → `GPIO 34`
   - Broche `GAIN` : reliée à `VDD` pour **40 dB** (recommandé en pièce avec musique forte), laissée en l'air pour **60 dB** (très sensible), ou reliée à `GND` pour **50 dB**.

---

## 4. Précautions de sécurité & dépannage rapide

- **Flash USB** : débranche l'alimentation 5V externe (ou coupe le fil `+5V`) avant de brancher le câble USB au PC pour éviter les retours de courant.
- **Scintillements ou couleurs aléatoires** : vérifie la masse commune `GND`, ajoute une résistance `330 Ω` sur `DATA`, et si le fil de données dépasse `1 m`, utilise un **level shifter 3,3V → 5V** (`74AHCT125`).
- **Surchauffe de la carte** : vérifie que `VIN` reçoit bien **5 V** (pas 12 V) et qu'aucun ruban LED n'est alimenté à travers la carte elle-même (le `+5V` des LEDs doit venir directement de l'alimentation).
