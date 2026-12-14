#pragma once

#include <FastLED.h>
#include "led_layout.h"

// --- Pilier vertical WS2812 (4 bandes en face × 17 LEDs de hauteur, zigzag) ---
// x = 0..3 (bandes gauche -> droite)
// y = 0..16 (hauteur bas -> haut)
//   Bande 0 (x=0) : 0..16  (bas -> haut)
//   Bande 1 (x=1) : 33..17 (bas -> haut, 17 en haut)
//   Bande 2 (x=2) : 34..50 (bas -> haut)
//   Bande 3 (x=3) : 67..51 (bas -> haut, 51 en haut)
#define PILLAR_W NUM_ROWS
#define PILLAR_H NUM_COLS

uint16_t pillarIndex(uint8_t x, uint8_t y);
void pillarSet(uint8_t x, uint8_t y, CRGB color);
void pillarAdd(uint8_t x, uint8_t y, CRGB color);
void pillarBlend(uint8_t x, uint8_t y, CRGB color, fract8 amount);
CRGB pillarGet(uint8_t x, uint8_t y);
void pillarFillRow(uint8_t y, CRGB color);
void pillarAddRow(uint8_t y, CRGB color);

// Compatibilité avec les anciens helpers
uint16_t centerIndex(uint8_t wireY, uint8_t stripX);
uint8_t centerMidCol();
int centerColRadius(uint8_t y);
void centerSetPhys(uint8_t y, uint8_t x, CRGB color);
void centerAddPhys(uint8_t y, uint8_t x, CRGB color);

// --- Bandeaux WS2815 (optionnels, actifs seulement si ENABLE_WS2815 == 1) ---
int lineSignedDist(int wireIndex);
int lineAbsDist(int wireIndex);
int lineMaxAbsDist();
void lineClear();
void lineSetWire(int wireIndex, CRGB color);
void lineSetLeft(int d, CRGB color);
void lineSetRight(int d, CRGB color);
void lineAddLeft(int d, CRGB color);
void lineAddRight(int d, CRGB color);
void lineBlendLeft(int d, CRGB color, fract8 amount);
void lineBlendRight(int d, CRGB color, fract8 amount);
void lineFade(uint8_t amount);
void lineMirrorFromPillarHeight(uint8_t levelY, uint8_t hueBase);
void lineMirrorFromPillar2D();
