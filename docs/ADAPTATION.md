# Adapter le projet à ton électronique

L'objectif de ce dépôt est que tu puisses **récupérer le moteur d'effets, la détection audio et l'interface web** pour ton propre montage (barre LED 1D, panneau matriciel, autre carte, autre type de LED ou autre micro) en ne modifiant que **1 ou 2 fichiers**.

---

## 1. Changer la carte ou les broches (GPIO)

Tout se passe dans [`code/led_layout.h`](../code/led_layout.h) :

```cpp
// Exemple pour ESP8266 (NodeMCU / Wemos D1 Mini)
#define ENABLE_WS2815 0
#define PIN_WS2812    15 // D8 (ou D4/D5/D6 selon ton câblage)
#define MIC_PIN       A0
#define VUMETER_BTN1  13 // D7
#define VUMETER_BTN2  2  // D4
```

Sur **ESP32**, modifie simplement le bloc `#if defined(ARDUINO_ARCH_ESP32)` en haut du même fichier :
- Choisis n'importe quel GPIO libre en sortie pour `PIN_WS2812` (évite les broches de strapping `0`, `2`, `12`, `15` si possible).
- Choisis impérativement une broche **ADC1** (`32`, `33`, `34`, `35`, `36`, `39`) pour `MIC_PIN`.

> Si tu n'as pas de boutons physiques, laisse les `#define` tels quels : le pull-up interne maintient les broches à `HIGH` et tu peux tout contrôler depuis l'interface web.

---

## 2. Adapter la topologie des LEDs

### Cas A — Autre taille de pilier ou matrice 2D (ex : 2×30, 8×8, 4×25…)

Dans [`code/led_layout.h`](../code/led_layout.h), modifie simplement :

```cpp
#define NUM_ROWS 4   // Nombre de colonnes / bandes parallèles
#define NUM_COLS 17  // Nombre de LEDs en hauteur par bande
```

Les 32 effets utilisent les coordonnées logiques `(x, y)` via `pillarSet(x, y, color)` et s'adaptent automatiquement à `NUM_ROWS` et `NUM_COLS` !

### Cas B — Simple ruban linéaire 1D (une seule bande)

Met simplement :
```cpp
#define NUM_ROWS 1
#define NUM_COLS 60  // Le nombre total de LEDs de ton ruban
```
Tous les effets verticaux et audio fonctionneront directement sur ton ruban 1D.

### Cas C — Sens de câblage différent (non-zigzag, départ en haut, miroir…)

Ouvre [`code/layout_map.cpp`](../code/layout_map.cpp) et adapte uniquement la fonction de mapping `pillarIndex(x, y)` :

- **Zigzag vertical (par défaut)** : colonnes paires montent (`0 → NUM_COLS-1`), colonnes impaires descendent (`NUM_COLS-1 → 0`).
- **Toutes les colonnes dans le même sens (pas de zigzag)** : remplace la branche impaire par `x * NUM_COLS + y`.
- **Départ par le haut** : remplace `y` par `(NUM_COLS - 1 - y)`.

Aucune animation dans `modes_extended.cpp` n'a besoin d'être modifiée !

---

## 3. Changer le type de LED ou l'ordre des couleurs

Dans [`code/code.ino`](../code/code.ino), repère l'initialisation `FastLED.addLeds` dans `setup()` :

```cpp
// Par défaut : WS2812B ordre GRB
FastLED.addLeds<WS2812B, PIN_WS2812, GRB>(leds, NUM_LEDS);
```

- **Couleurs inversées (rouge/vert échangés)** : change `GRB` en `RGB` ou `BRG`.
- **Autre chipset** : remplace `WS2812B` par `WS2811`, `WS2813`, `WS2815`, `SK6812`, `NEOPIXEL`…
- **Limiteur de courant** : ajuste `FastLED.setMaxPowerInVoltsAndMilliamps(5, 3000)` dans `code.ino` selon la capacité réelle de ton alimentation (ex. `5, 2000` pour une alim 2A, `12, 3000` pour du WS2815 12V).

---

## 4. Adapter à ton module microphone

Le code gère **automatiquement** le point milieu (offset DC) et le plancher de bruit au démarrage (calibration sur 1 seconde au boot), ce qui le rend compatible avec la plupart des micros analogiques :

| Micro | Alimentation | Comportement recommandé |
| :--- | :---: | :--- |
| **MAX9814** (AGC intégré) | `3,3 V` | Excellent pour la musique forte : règle `GAIN` sur `VDD` (40 dB) pour éviter la saturation. |
| **MAX4466** (potentiomètre) | `3,3 V` | Tourne le potentiomètre au dos à ~50 %, puis ajuste `Plafond entrée` dans l'interface web. |
| **KY-037 / KY-038** (sortie `AO`) | `3,3 V` | Utilise la broche analogique `AO` (pas `DO`) et règle la vis pour que la LED témoin clignote sur les basses. |

Tu peux relancer une calibration à tout moment depuis l'interface web (bouton **Calibrer micro**).

---

## 5. Ajouter ton propre effet

1. Dans [`code/app_state.cpp`](../code/app_state.cpp) : incrémente `NB_MODE` (Son) ou `NB_AMBIENT` (Déco) et ajoute le nom de ton effet dans `MODE_NAMES[]` ou `AMBIENT_NAMES[]`.
2. Dans [`code/modes_extended.cpp`](../code/modes_extended.cpp) : écris ta fonction d'animation en utilisant `pillarSet(x, y, color)` (pour le pilier 2D) et appelle-la dans le `switch` de `runSoundMode()` ou `runAmbientMode()`.
3. L'interface web récupère automatiquement la liste des modes depuis `/state` : **aucune modification HTML/JS n'est nécessaire** !

---

## 6. Synchroniser plusieurs lampes ensemble (UDP)

Chaque module (ESP8266 ou ESP32) embarque [`sync_udp.cpp`](../code/sync_udp.cpp) :
- Quand la case **Sync UDP** est activée dans l'interface web, tout changement (profil, effet, luminosité, mode Démo) est diffusé en broadcast UDP sur le réseau local.
- Tous les autres modules connectés au même Wi-Fi adoptent instantanément le même état tout en gardant leur propre micro local pour une latence audio quasi nulle.
