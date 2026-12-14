#include "layout_map.h"

extern CRGB leds[];
extern CRGB leds2815[];

uint16_t pillarIndex(uint8_t x, uint8_t y)
{
  if (x >= PILLAR_W)
    x = PILLAR_W - 1;
  if (y >= PILLAR_H)
    y = PILLAR_H - 1;
  const uint8_t wireY = (x & 1) ? (uint8_t)((PILLAR_H - 1) - y) : y;
  return (uint16_t)x * PILLAR_H + wireY;
}

void pillarSet(uint8_t x, uint8_t y, CRGB color)
{
  if (x >= PILLAR_W || y >= PILLAR_H)
    return;
  leds[pillarIndex(x, y)] = color;
}

void pillarAdd(uint8_t x, uint8_t y, CRGB color)
{
  if (x >= PILLAR_W || y >= PILLAR_H)
    return;
  leds[pillarIndex(x, y)] += color;
}

void pillarBlend(uint8_t x, uint8_t y, CRGB color, fract8 amount)
{
  if (x >= PILLAR_W || y >= PILLAR_H)
    return;
  nblend(leds[pillarIndex(x, y)], color, amount);
}

CRGB pillarGet(uint8_t x, uint8_t y)
{
  if (x >= PILLAR_W || y >= PILLAR_H)
    return CRGB::Black;
  return leds[pillarIndex(x, y)];
}

void pillarFillRow(uint8_t y, CRGB color)
{
  if (y >= PILLAR_H)
    return;
  for (uint8_t x = 0; x < PILLAR_W; x++)
    leds[pillarIndex(x, y)] = color;
}

void pillarAddRow(uint8_t y, CRGB color)
{
  if (y >= PILLAR_H)
    return;
  for (uint8_t x = 0; x < PILLAR_W; x++)
    leds[pillarIndex(x, y)] += color;
}

uint16_t centerIndex(uint8_t wireY, uint8_t stripX)
{
  return pillarIndex(stripX, wireY);
}

uint8_t centerMidCol()
{
  return PILLAR_H / 2;
}

int centerColRadius(uint8_t y)
{
  return abs((int)y - (int)centerMidCol());
}

void centerSetPhys(uint8_t y, uint8_t x, CRGB color)
{
  pillarSet(x, y, color);
}

void centerAddPhys(uint8_t y, uint8_t x, CRGB color)
{
  pillarAdd(x, y, color);
}

int lineSignedDist(int wireIndex)
{
  if (wireIndex < 0 || wireIndex >= LEN_LINE)
    return 0;
  if (wireIndex < LEN_SEG_29)
    return -(LEN_SEG_29 - wireIndex);
  return wireIndex - LEN_SEG_29 + 1;
}

int lineAbsDist(int wireIndex)
{
  return abs(lineSignedDist(wireIndex));
}

int lineMaxAbsDist()
{
  return LEN_SEG_53;
}

void lineClear()
{
#if ENABLE_WS2815
  fill_solid(leds2815, NUM_LEDS_2815, CRGB::Black);
#endif
}

void lineSetWire(int wireIndex, CRGB color)
{
#if ENABLE_WS2815
  if (wireIndex >= 0 && wireIndex < LEN_LINE)
    leds2815[wireIndex] = color;
#else
  (void)wireIndex;
  (void)color;
#endif
}

// Accès depuis le pilier central (0 = contre le pilier) :
//   Gauche : d = 0..28 -> wireIndex = 28 - d
//   Droite : d = 0..52 -> wireIndex = 29 + d
void lineSetLeft(int d, CRGB color)
{
#if ENABLE_WS2815
  if (d >= 0 && d < LEN_SEG_29)
    leds2815[(LEN_SEG_29 - 1) - d] = color;
#else
  (void)d; (void)color;
#endif
}

void lineSetRight(int d, CRGB color)
{
#if ENABLE_WS2815
  if (d >= 0 && d < LEN_SEG_53)
    leds2815[LEN_SEG_29 + d] = color;
#else
  (void)d; (void)color;
#endif
}

void lineAddLeft(int d, CRGB color)
{
#if ENABLE_WS2815
  if (d >= 0 && d < LEN_SEG_29)
    leds2815[(LEN_SEG_29 - 1) - d] += color;
#else
  (void)d; (void)color;
#endif
}

void lineAddRight(int d, CRGB color)
{
#if ENABLE_WS2815
  if (d >= 0 && d < LEN_SEG_53)
    leds2815[LEN_SEG_29 + d] += color;
#else
  (void)d; (void)color;
#endif
}

void lineBlendLeft(int d, CRGB color, fract8 amount)
{
#if ENABLE_WS2815
  if (d >= 0 && d < LEN_SEG_29)
    nblend(leds2815[(LEN_SEG_29 - 1) - d], color, amount);
#else
  (void)d; (void)color; (void)amount;
#endif
}

void lineBlendRight(int d, CRGB color, fract8 amount)
{
#if ENABLE_WS2815
  if (d >= 0 && d < LEN_SEG_53)
    nblend(leds2815[LEN_SEG_29 + d], color, amount);
#else
  (void)d; (void)color; (void)amount;
#endif
}

void lineFade(uint8_t amount)
{
#if ENABLE_WS2815
  fadeToBlackBy(leds2815, NUM_LEDS_2815, amount);
#else
  (void)amount;
#endif
}

void lineMirrorFromPillarHeight(uint8_t levelY, uint8_t hueBase)
{
  (void)levelY;
  (void)hueBase;
}

// Projette avec interpolation linéaire le pilier 4×17 sur les 82 WS2815 (29 gauche | 53 droite) :
//   - bande x=1 -> bras gauche (29 LEDs, d=0 contre le pilier -> d=28 extrémité)
//   - bande x=2 -> bras droit  (53 LEDs, d=0 contre le pilier -> d=52 extrémité)
// Coût : 0 octet RAM, ~0,2 ms CPU sur NodeMCU 80 MHz.
void lineMirrorFromPillar2D()
{
#if ENABLE_WS2815
  const uint16_t maxY16 = (uint16_t)((PILLAR_H - 1) << 4);
  for (int d = 0; d < LEN_SEG_29; d++)
  {
    const uint16_t pos16 = (uint16_t)(((uint32_t)d * maxY16) / (LEN_SEG_29 - 1));
    const uint8_t y0 = (uint8_t)(pos16 >> 4);
    const uint8_t y1 = (y0 + 1 < PILLAR_H) ? (uint8_t)(y0 + 1) : y0;
    const fract8 frac = (fract8)((pos16 & 0x0F) << 4);
    lineSetLeft(d, blend(pillarGet(1, y0), pillarGet(1, y1), frac));
  }
  for (int d = 0; d < LEN_SEG_53; d++)
  {
    const uint16_t pos16 = (uint16_t)(((uint32_t)d * maxY16) / (LEN_SEG_53 - 1));
    const uint8_t y0 = (uint8_t)(pos16 >> 4);
    const uint8_t y1 = (y0 + 1 < PILLAR_H) ? (uint8_t)(y0 + 1) : y0;
    const fract8 frac = (fract8)((pos16 & 0x0F) << 4);
    lineSetRight(d, blend(pillarGet(2, y0), pillarGet(2, y1), frac));
  }
#endif
}
