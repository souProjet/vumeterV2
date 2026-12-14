#include <FastLED.h>
#include "led_layout.h"
#include "layout_map.h"
#include "app_state.h"
#include "modes_extended.h"
#include "power_utils.h"

extern CRGB leds[];
extern CRGB leds2815[];
extern unsigned int sampleavg;
extern int peakspersec;

// --- Constantes audio & physique pilier (4×17 sur >1 m de hauteur) ---
// Note physique WS2812 : les 68 LEDs reçoivent les données en série (~2,04 ms)
// puis basculent (latch) toutes SIMULTANÉMENT à la fin du reset (>50 µs).
// Les décalages visibles proviennent surtout :
//   1. du pas discret (~6 cm/LED) -> corrigé par interpolation sub-pixel (×16) partout,
//   2. des variations de durée de frame (Wi-Fi/HTTP) -> corrigé par timing en dt (ms),
//   3. de la non-linéarité de l'œil en pièce sombre -> corrigé par gamma perceptuel,
//   4. de l'anisotropie physique (dy ≈ 3× dx) -> prise en compte dans les effets 2D.
#define SAMPLE_WINDOW 10
#define INPUT_FLOOR 10
#define NSAMPLES 48

// --- État partagé des animations ---
static unsigned long s_lastFrameMs = 0;

// Audio : bruit de fond adaptatif + AGC doux + enveloppe lissée + gravité pastille de crête
static uint16_t s_noiseFloor16 = (INPUT_FLOOR << 4);
static uint16_t s_autoPeak16 = (220 << 4); // Plafond dynamique AGC (en ×16)
static uint16_t s_env16 = 0; // 0..4080 (0..255 en ×16)
static uint16_t s_colEnv16[PILLAR_W] = {0, 0, 0, 0};
static int16_t s_peakPos16 = 0; // Position sub-pixel 0..(PILLAR_H-1)*16
static int16_t s_peakVel16 = 0; // Vitesse de chute (gravité)
static uint16_t s_peakHangMs = 0;

// Beat / moyenne glissante
static uint16_t s_sampleRing[NSAMPLES];
static uint32_t s_sampleSum = 0;
static uint8_t s_sampleIdx = 0;
static int s_peakCount = 0;
static unsigned long s_lastBeatMs = 0;
static bool s_beatTriggered = false;

// Ondes verticales sub-pixel (jusqu'à 4 ondes simultanées)
struct Ripple
{
  bool active;
  int16_t origin16;  // 0..(PILLAR_H-1)*16
  uint16_t radius16; // rayon en 1/16 de LED
  uint8_t speed16;   // vitesse en 1/16 de LED par 16 ms
  uint8_t hue;
  uint8_t brightness;
};
static Ripple s_ripples[4];

// Pulse 2D sub-pixel
static uint16_t s_pulseR16 = 0xFFFF;
static uint8_t s_pulseHue = 0;

// Simulation de feu 2D (4×17 = 68 octets) + cadence physique indépendante
static uint8_t s_heat[PILLAR_W][PILLAR_H];
static unsigned long s_lastFireStepMs = 0;

// Lucioles sub-pixel (dérive verticale douce + fondu sinusoïdal)
struct Firefly
{
  uint8_t x;
  uint16_t y16;    // position verticale sub-pixel 0..(PILLAR_H-1)*16
  int8_t vy;       // légère dérive verticale
  uint16_t phase16; // 0..65535 (cycle complet d'apparition/extinction)
  uint16_t speed16;
  uint8_t hue;
};
static Firefly s_flies[6];
static bool s_fliesInit = false;

// Scanner sub-pixel basé sur le temps
static uint16_t s_scanPhase16 = 0;

// Cascade audio fluide (buffer 4×17 + progression sub-pixel entre lignes)
static CRGB s_waterfall[PILLAR_W][PILLAR_H];
static uint16_t s_wfScroll16 = 0;

// Accumulateurs temporels pour les modes déco (indépendants du framerate)
static uint32_t s_timeAccumMs = 0;

// Gouttes partagées (Pluie d'orage, Matrix, Matrix audio) — 32 octets
struct Drop
{
  int16_t y16;
  uint8_t speed16;
  uint8_t hue;
  uint8_t bright;
  bool active;
};
static Drop s_drops[PILLAR_W];
static uint8_t s_lightningFlash = 0;

// Particules partagées (Feux d'artifice, Comètes audio) — 96 octets
struct Particle
{
  bool active;
  uint8_t x;
  int16_t y16;
  int16_t vy16;
  uint8_t hue;
  uint8_t bright;
};
static Particle s_parts[12];
static bool s_fwRocketActive = false;
static uint8_t s_fwRocketX = 1;
static int16_t s_fwRocketY16 = 0;
static int16_t s_fwRocketVy16 = 0;
static uint8_t s_fwRocketHue = 0;
static unsigned long s_fwNextMs = 0;

// Égaliseur 4 bandes (enveloppes & crêtes indépendantes par colonne)
static uint16_t s_eqEnv16[PILLAR_W] = {0, 0, 0, 0};
static int16_t s_eqPeak16[PILLAR_W] = {0, 0, 0, 0};
static uint16_t s_spiralPhase16 = 0;

// --- Palettes calibrées pour une chambre / coin de lit ---
static const CRGBPalette16 kFirePalette(
    CRGB(0, 0, 0), CRGB(32, 3, 0), CRGB(105, 10, 0), CRGB(175, 28, 0),
    CRGB(225, 60, 0), CRGB(255, 105, 6), CRGB(255, 155, 20), CRGB(255, 200, 65),
    CRGB(255, 230, 130), CRGB(255, 245, 190), CRGB(255, 200, 65), CRGB(255, 130, 12),
    CRGB(200, 42, 0), CRGB(125, 14, 0), CRGB(48, 4, 0), CRGB(0, 0, 0));

static const CRGBPalette16 kPlasmaFirePalette(
    CRGB(0, 0, 0), CRGB(8, 2, 36), CRGB(24, 10, 105), CRGB(45, 22, 175),
    CRGB(20, 75, 225), CRGB(10, 150, 255), CRGB(40, 215, 255), CRGB(140, 245, 255),
    CRGB(220, 250, 255), CRGB(255, 255, 255), CRGB(140, 245, 255), CRGB(30, 180, 255),
    CRGB(40, 50, 210), CRGB(28, 12, 125), CRGB(10, 4, 48), CRGB(0, 0, 0));

static const CRGBPalette16 kNebulaPalette(
    CRGB(3, 2, 12), CRGB(14, 4, 34), CRGB(38, 8, 72), CRGB(75, 14, 115),
    CRGB(125, 20, 135), CRGB(180, 35, 125), CRGB(140, 28, 150), CRGB(82, 22, 165),
    CRGB(32, 32, 155), CRGB(18, 65, 140), CRGB(45, 24, 120), CRGB(95, 16, 110),
    CRGB(145, 25, 105), CRGB(65, 10, 85), CRGB(20, 5, 42), CRGB(3, 2, 12));

static const CRGBPalette16 kAuroraPalette(
    CRGB(1, 6, 16), CRGB(2, 20, 34), CRGB(0, 65, 62), CRGB(8, 135, 88),
    CRGB(38, 195, 112), CRGB(16, 160, 145), CRGB(12, 92, 155), CRGB(48, 38, 148),
    CRGB(98, 28, 160), CRGB(125, 34, 132), CRGB(62, 28, 122), CRGB(12, 72, 112),
    CRGB(4, 120, 98), CRGB(12, 178, 104), CRGB(4, 45, 55), CRGB(1, 6, 16));

static const CRGBPalette16 kSunsetPalette(
    CRGB(255, 95, 10), CRGB(255, 68, 16), CRGB(240, 44, 38), CRGB(210, 30, 72),
    CRGB(162, 26, 102), CRGB(108, 20, 118), CRGB(60, 16, 105), CRGB(28, 12, 75),
    CRGB(12, 9, 44), CRGB(28, 12, 75), CRGB(75, 18, 110), CRGB(145, 26, 106),
    CRGB(205, 36, 68), CRGB(240, 56, 28), CRGB(255, 85, 14), CRGB(255, 95, 10));

static const CRGBPalette16 kLavaPalette(
    CRGB(16, 2, 22), CRGB(45, 5, 40), CRGB(96, 8, 56), CRGB(168, 18, 58),
    CRGB(228, 48, 34), CRGB(255, 102, 18), CRGB(255, 158, 34), CRGB(255, 118, 24),
    CRGB(212, 38, 48), CRGB(148, 14, 62), CRGB(82, 7, 54), CRGB(36, 4, 34),
    CRGB(16, 2, 22), CRGB(26, 4, 28), CRGB(20, 3, 25), CRGB(16, 2, 22));

// ############################################################################################################
//                                 HELPERS PERCEPTUELS & RENDU SUB-PIXEL (×16)
// ############################################################################################################

// Correction gamma perceptuelle douce (x^2 vidéo) pour des dégradés riches en pièce sombre
static inline uint8_t gamma8(uint8_t x)
{
  return scale8_video(x, x);
}

static inline CRGB applyGamma(CRGB c)
{
  c.r = gamma8(c.r);
  c.g = gamma8(c.g);
  c.b = gamma8(c.b);
  return c;
}

// Ajoute une couleur à une position verticale sub-pixel (pos16 = y * 16) sur une colonne x
static void pillarAddSubpixelY(uint8_t x, int16_t pos16, CRGB color)
{
  if (x >= PILLAR_W || pos16 < -15 || pos16 > (int16_t)((PILLAR_H - 1) * 16 + 15))
    return;

  const int16_t y0 = (pos16 >= 0) ? (pos16 >> 4) : -1;
  const uint8_t frac = (uint8_t)((pos16 - (y0 << 4)) << 4); // 0..240

  if (y0 >= 0 && y0 < PILLAR_H)
  {
    CRGB c0 = color;
    c0.nscale8_video((uint8_t)(255 - frac));
    pillarAdd(x, (uint8_t)y0, c0);
  }
  const int16_t y1 = y0 + 1;
  if (y1 >= 0 && y1 < PILLAR_H && frac > 0)
  {
    CRGB c1 = color;
    c1.nscale8_video(frac);
    pillarAdd(x, (uint8_t)y1, c1);
  }
}

// Ajoute une ligne horizontale complète à une hauteur sub-pixel (pos16 = y * 16)
static void pillarAddRowSubpixel(int16_t pos16, CRGB color)
{
  for (uint8_t x = 0; x < PILLAR_W; x++)
    pillarAddSubpixelY(x, pos16, color);
}

// Retourne le dt écoulé en ms (borné entre 8 et 80 ms pour absorber tout pic Wi-Fi/HTTP)
static uint16_t stepDeltaMs()
{
  const unsigned long now = millis();
  unsigned long dt = (s_lastFrameMs == 0) ? 25 : (now - s_lastFrameMs);
  s_lastFrameMs = now;
  if (dt < 8)
    dt = 8;
  if (dt > 80)
    dt = 80;
  s_timeAccumMs += dt;
  return (uint16_t)dt;
}

void resetAnimationState()
{
  s_lastFrameMs = millis();
  s_env16 = 0;
  for (uint8_t x = 0; x < PILLAR_W; x++)
    s_colEnv16[x] = 0;
  s_peakPos16 = 0;
  s_peakVel16 = 0;
  s_peakHangMs = 0;
  s_beatTriggered = false;
  s_pulseR16 = 0xFFFF;
  for (uint8_t i = 0; i < 4; i++)
    s_ripples[i].active = false;
  ::memset(s_heat, 0, sizeof(s_heat));
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    s_eqEnv16[x] = 0;
    s_eqPeak16[x] = 0;
    s_drops[x].active = false;
    for (uint8_t y = 0; y < PILLAR_H; y++)
      s_waterfall[x][y] = CRGB::Black;
  }
  for (uint8_t i = 0; i < 12; i++)
    s_parts[i].active = false;
  s_fwRocketActive = false;
  s_lightningFlash = 0;
  s_wfScroll16 = 0;
}

// ############################################################################################################
//                           ACQUISITION AUDIO, BRUIT DE FOND ADAPTATIF & ENVELOPPE
// ############################################################################################################

// Calibration automatique au démarrage (~320 ms) : mesure le bruit ambiant réel
// et initialise le plancher de silence + la moyenne glissante sans faux pics au boot.
void calibrateMicAtBoot()
{
  uint32_t sumP2p = 0;
  uint16_t maxP2p = 0;
  const uint8_t passes = 32;

  for (uint8_t k = 0; k < passes; k++)
  {
    const unsigned long startMs = millis();
    uint16_t sMax = 0;
    uint16_t sMin = 1023;
    while (millis() - startMs < SAMPLE_WINDOW)
    {
      const uint16_t s = (uint16_t)analogRead(MIC_PIN);
      if (s < 1024)
      {
        if (s > sMax)
          sMax = s;
        if (s < sMin)
          sMin = s;
      }
#if !defined(ARDUINO_ARCH_ESP32)
      delayMicroseconds(180);
#endif
      yield();
    }
    const uint16_t p2p = (sMax > sMin) ? (uint16_t)(sMax - sMin) : 0;
    sumP2p += p2p;
    if (p2p > maxP2p)
      maxP2p = p2p;
  }

  const uint16_t avgNoise = (uint16_t)(sumP2p / passes);
  const uint16_t bootFloor = (uint16_t)constrain((int)avgNoise + 6, INPUT_FLOOR, 240);
  s_noiseFloor16 = (uint16_t)(bootFloor << 4);
  s_autoPeak16 = (uint16_t)(max((int)bootFloor + 140, (int)maxP2p + 80) << 4);

  // Pré-remplit l'anneau pour que sampleavg soit juste dès la première milliseconde
  s_sampleSum = 0;
  for (uint8_t i = 0; i < NSAMPLES; i++)
  {
    s_sampleRing[i] = avgNoise;
    s_sampleSum += avgNoise;
  }
  s_sampleIdx = 0;
  sampleavg = avgNoise;
  lastMicPeak = avgNoise;

  Serial.printf("Calib micro boot: bruit=%u floor=%u ceiling=%u beat=%u\n",
                avgNoise, bootFloor, inputCeiling, beatThreshold);
}

static uint16_t samplePeakToPeak()
{
  const unsigned long startMs = millis();
  uint16_t signalMax = 0;
  uint16_t signalMin = 1023;

  while (millis() - startMs < SAMPLE_WINDOW)
  {
    const uint16_t s = (uint16_t)analogRead(MIC_PIN);
    if (s < 1024)
    {
      if (s > signalMax)
        signalMax = s;
      if (s < signalMin)
        signalMin = s;
    }
#if !defined(ARDUINO_ARCH_ESP32)
    delayMicroseconds(180);
#endif
    yield();
  }

  const uint16_t p2p = (signalMax > signalMin) ? (uint16_t)(signalMax - signalMin) : 0;
  lastMicPeak = (int)p2p;

  // Bruit de fond adaptatif : descend vite si la pièce est silencieuse, remonte très lentement
  const uint16_t p2p16 = (uint16_t)(p2p << 4);
  if (p2p16 < s_noiseFloor16)
  {
    s_noiseFloor16 = (uint16_t)((s_noiseFloor16 * 7 + p2p16) >> 3);
  }
  else if (p2p < (uint16_t)(inputCeiling / 4))
  {
    if (s_noiseFloor16 < (uint16_t)(160 << 4))
      s_noiseFloor16++;
  }
  if (s_noiseFloor16 < (INPUT_FLOOR << 4))
    s_noiseFloor16 = (INPUT_FLOOR << 4);

  // AGC doux : suit les crêtes musicales (monte vite, redescend lentement sur ~4 s)
  const uint16_t minAuto16 = (uint16_t)(((s_noiseFloor16 >> 4) + 80) << 4);
  if (p2p16 > s_autoPeak16)
  {
    s_autoPeak16 = (uint16_t)((s_autoPeak16 * 3 + p2p16) >> 2);
  }
  else if (s_autoPeak16 > minAuto16)
  {
    const uint16_t drop = max((uint16_t)1, (uint16_t)((s_autoPeak16 - minAuto16) >> 7));
    s_autoPeak16 = (uint16_t)(s_autoPeak16 - drop);
  }

  // Moyenne glissante + détection de beat adaptative à la dynamique réelle
  s_sampleSum = s_sampleSum + p2p - s_sampleRing[s_sampleIdx];
  s_sampleRing[s_sampleIdx] = p2p;
  s_sampleIdx = (uint8_t)((s_sampleIdx + 1) % NSAMPLES);
  sampleavg = (unsigned int)(s_sampleSum / NSAMPLES);

  EVERY_N_MILLISECONDS(1000)
  {
    peakspersec = s_peakCount;
    s_peakCount = 0;
  }

  const unsigned long now = millis();
  const uint16_t floorVal = (uint16_t)(s_noiseFloor16 >> 4);
  const uint16_t autoPeakVal = (uint16_t)(s_autoPeak16 >> 4);
  const uint16_t dyn = (autoPeakVal > floorVal + 35) ? (uint16_t)(autoPeakVal - floorVal) : 35;
  const uint16_t beatMargin = (uint16_t)(((uint32_t)dyn * beatThreshold) / 100UL + 12);
  const uint16_t threshold = (uint16_t)(max((unsigned int)floorVal, sampleavg) + beatMargin);

  if (p2p > threshold && p2p > (floorVal + 20) && (now - s_lastBeatMs) > 95)
  {
    s_beatTriggered = true;
    s_peakCount++;
    s_lastBeatMs = now;
  }
  else
  {
    s_beatTriggered = false;
  }

  return p2p;
}

// Convertit p2p en enveloppe 0..255 lissée en fonction de dt (attaque instantanée, descente soyeuse)
static uint8_t updateAudioEnvelope(uint16_t p2p, uint16_t dtMs)
{
  const uint16_t floorVal = (uint16_t)((s_noiseFloor16 >> 4) + 6);
  // Plafond effectif : AGC doux borné par le slider manuel inputCeiling
  const uint16_t effCeiling = (uint16_t)min((int)inputCeiling, max((int)floorVal + 75, (int)(s_autoPeak16 >> 4)));
  uint16_t target = 0;
  if (p2p > floorVal)
  {
    const uint32_t span = (uint32_t)max((int)effCeiling - (int)floorVal, 45);
    uint32_t norm = (uint32_t)(p2p - floorVal) * 255UL / span;
    if (norm > 255)
      norm = 255;
    // Courbe perceptuelle douce (2/3 linéaire + 1/3 quadratique)
    const uint16_t curved = (uint16_t)((norm * norm) >> 8);
    target = (uint16_t)((norm * 2 + curved) / 3);
  }

  const uint16_t target16 = (uint16_t)(target << 4);
  if (target16 > s_env16)
  {
    // Attaque rapide (~70%)
    s_env16 = (uint16_t)(s_env16 + (((target16 - s_env16) * 11) >> 4));
  }
  else
  {
    // Descente proportionnelle à dtMs pour une vitesse constante quel que soit le framerate
    const uint16_t decayFactor = (uint16_t)min((uint32_t)12, ((uint32_t)dtMs * 4) / 25 + 1);
    s_env16 = (uint16_t)(s_env16 - (((s_env16 - target16) * decayFactor) >> 4));
  }
  return (uint8_t)(s_env16 >> 4);
}

// Couleur VU classique (émeraude en bas -> jaune -> ambre -> corail/rouge en haut)
static CRGB vuGradientColor(uint8_t y)
{
  const uint8_t hue = (uint8_t)map(y, 0, PILLAR_H - 1, 98, 0);
  return applyGamma(CHSV(hue, 235, 255));
}

// Dessine une colonne verticale y=0..PILLAR_H-1 avec anti-aliasing (sub-pixel) sur la LED du sommet
static void drawSmoothColumn(uint8_t x, uint16_t heightSub16, bool useHueShift, uint8_t hueShift)
{
  const uint8_t fullLeds = (uint8_t)(heightSub16 >> 4);
  const uint8_t frac = (uint8_t)((heightSub16 & 0x0F) << 4); // 0..240

  for (uint8_t y = 0; y < PILLAR_H; y++)
  {
    CRGB c = useHueShift
                 ? applyGamma(CHSV((uint8_t)(hueShift + y * 8), 230, 255))
                 : vuGradientColor(y);

    if (y < fullLeds)
    {
      pillarSet(x, y, c);
    }
    else if (y == fullLeds && frac > 8)
    {
      c.nscale8_video(gamma8(frac));
      pillarSet(x, y, c);
    }
    else
    {
      pillarSet(x, y, CRGB::Black);
    }
  }
}

// Pastille de crête sub-pixel avec temps de maintien + vraie gravité (accélération progressive)
static void updatePeakGravity(int16_t currentTop16, int16_t maxPos16, uint16_t dtMs)
{
  if (currentTop16 >= s_peakPos16)
  {
    s_peakPos16 = min(currentTop16, maxPos16);
    s_peakVel16 = 0;
    s_peakHangMs = 240;
  }
  else if (s_peakHangMs > dtMs)
  {
    s_peakHangMs -= dtMs;
  }
  else
  {
    s_peakHangMs = 0;
    // Gravité douce : accélère progressivement
    s_peakVel16 = (int16_t)min(24, (int)s_peakVel16 + (int)max(1, (int)(dtMs / 18)));
    s_peakPos16 -= (int16_t)((s_peakVel16 * (int)dtMs) / 40);
    if (s_peakPos16 < 0)
    {
      s_peakPos16 = 0;
      s_peakVel16 = 0;
    }
  }
}

// ############################################################################################################
//                                          11 MODES SON (4×17)
// ############################################################################################################

// Mode 0 : VU Classique (bas -> haut, 4 bandes alignées + pastille de crête à gravité + sub-pixel)
static void modeVuClassic(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint16_t heightSub = (uint16_t)(((uint32_t)env * ((PILLAR_H - 1) * 16 + 15)) / 255);

  for (uint8_t x = 0; x < PILLAR_W; x++)
    drawSmoothColumn(x, heightSub, false, 0);

  updatePeakGravity((int16_t)heightSub, (int16_t)((PILLAR_H - 1) * 16), dtMs);
  if (s_peakPos16 > 6)
    pillarAddRowSubpixel(s_peakPos16, CRGB(255, 225, 165));

  lineMirrorFromPillarHeight((uint8_t)(heightSub >> 4), 96);
  showLeds();
}

// Mode 1 : VU Symétrique (part du centre y=8 vers le haut ET vers le bas, sub-pixel + gravité)
static void modeVuSymmetric(uint16_t dtMs)
{
  const uint8_t hueDrift = (uint8_t)(140 + (s_timeAccumMs / 90));
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint8_t halfH = PILLAR_H / 2; // 8
  const uint16_t spanSub = (uint16_t)(((uint32_t)env * (halfH * 16 + 15)) / 255);
  const uint8_t fullR = (uint8_t)(spanSub >> 4);
  const uint8_t frac = (uint8_t)((spanSub & 0x0F) << 4);

  fill_solid(leds, NUM_LEDS, CRGB::Black);

  for (uint8_t r = 0; r <= halfH; r++)
  {
    CRGB c = applyGamma(CHSV((uint8_t)(hueDrift + r * 14), 230, 255));
    if (r < fullR)
    {
      pillarFillRow((uint8_t)(halfH + r), c);
      pillarFillRow((uint8_t)(halfH - r), c);
    }
    else if (r == fullR && frac > 8)
    {
      c.nscale8_video(gamma8(frac));
      pillarFillRow((uint8_t)(halfH + r), c);
      pillarFillRow((uint8_t)(halfH - r), c);
    }
  }

  updatePeakGravity((int16_t)spanSub, (int16_t)(halfH * 16), dtMs);
  if (s_peakPos16 > 6)
  {
    const CRGB pCol = CRGB(255, 230, 185);
    pillarAddRowSubpixel((int16_t)(halfH * 16 + s_peakPos16), pCol);
    pillarAddRowSubpixel((int16_t)(halfH * 16 - s_peakPos16), pCol);
  }

  lineMirrorFromPillarHeight((uint8_t)(fullR * 2), hueDrift);
  showLeds();
}

// Mode 2 : VU 4 Colonnes (relief 3D : centre rapide & haut, bords en cascade déphasée + crête)
static void modeVuFourCols(uint16_t dtMs)
{
  const uint8_t hueBase = (uint8_t)(155 + (s_timeAccumMs / 110));
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint16_t centerTarget = (uint16_t)(((uint32_t)env * ((PILLAR_H - 1) * 16 + 15)) / 255);
  const uint16_t sideTarget = (uint16_t)((centerTarget * 12) >> 4); // ~75 % sur les bords

  s_colEnv16[1] = centerTarget;
  s_colEnv16[2] = centerTarget;
  // Lissage dt-indépendant sur les 2 colonnes extérieures
  const uint8_t alpha = (uint8_t)min(12, max(2, (int)(dtMs / 7)));
  s_colEnv16[0] = (uint16_t)(((uint32_t)s_colEnv16[0] * (16 - alpha) + (uint32_t)sideTarget * alpha) >> 4);
  s_colEnv16[3] = (uint16_t)(((uint32_t)s_colEnv16[3] * (16 - alpha) + (uint32_t)sideTarget * alpha) >> 4);

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    const uint8_t shift = (x == 1 || x == 2) ? hueBase : (uint8_t)(hueBase + 24);
    drawSmoothColumn(x, s_colEnv16[x], true, shift);
  }

  updatePeakGravity((int16_t)centerTarget, (int16_t)((PILLAR_H - 1) * 16), dtMs);
  if (s_peakPos16 > 6)
  {
    pillarAddSubpixelY(1, s_peakPos16, CRGB(255, 240, 210));
    pillarAddSubpixelY(2, s_peakPos16, CRGB(255, 240, 210));
  }

  lineMirrorFromPillarHeight((uint8_t)(centerTarget >> 4), hueBase);
  showLeds();
}

// Modes 3 & 4 : Ondes verticales sub-pixel (fluides sur >1 m, vitesse constante en dt)
static void modeSoundRipples(bool glitter, uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint8_t fadeAmt = (uint8_t)min(90, (int)(dtMs * 2));
  fadeToBlackBy(leds, NUM_LEDS, fadeAmt);

  if (s_beatTriggered)
  {
    for (uint8_t i = 0; i < 4; i++)
    {
      if (!s_ripples[i].active)
      {
        s_ripples[i].active = true;
        s_ripples[i].origin16 = (int16_t)random8(2, PILLAR_H - 2) * 16;
        s_ripples[i].radius16 = 0;
        s_ripples[i].speed16 = (uint8_t)random8(6, 11);
        s_ripples[i].hue = (uint8_t)(s_timeAccumMs / 35 + peakspersec * 17);
        s_ripples[i].brightness = (uint8_t)max((int)env, 175);
        break;
      }
    }
  }

  // Halo de fond très discret réactif au volume
  const uint8_t bgVal = gamma8(scale8(env, 42));
  if (bgVal > 1)
  {
    const CRGB bg = CHSV((uint8_t)(s_timeAccumMs / 65), 210, bgVal);
    for (uint8_t i = 0; i < NUM_LEDS; i++)
      leds[i] += bg;
  }

  for (uint8_t i = 0; i < 4; i++)
  {
    if (!s_ripples[i].active)
      continue;

    const CRGB col = applyGamma(CHSV(s_ripples[i].hue, 225, s_ripples[i].brightness));
    const int16_t up16 = s_ripples[i].origin16 + (int16_t)s_ripples[i].radius16;
    const int16_t dn16 = s_ripples[i].origin16 - (int16_t)s_ripples[i].radius16;

    pillarAddRowSubpixel(up16, col);
    if (s_ripples[i].radius16 > 4)
      pillarAddRowSubpixel(dn16, col);

    s_ripples[i].radius16 += (uint16_t)(((uint32_t)s_ripples[i].speed16 * dtMs) / 16);
    const uint8_t decay = (uint8_t)max(165, 255 - (int)(dtMs * 2));
    s_ripples[i].brightness = scale8(s_ripples[i].brightness, decay);

    if (s_ripples[i].radius16 > (uint16_t)(PILLAR_H * 16) || s_ripples[i].brightness < 12)
      s_ripples[i].active = false;
  }

  if (glitter && env > 28 && random8() < scale8(env, 180))
    pillarAdd(random8(PILLAR_W), random8(PILLAR_H), CRGB(255, 235, 190));

  lineMirrorFromPillarHeight((uint8_t)(env >> 4), (uint8_t)(s_timeAccumMs / 40));
  showLeds();
}

// Mode 5 : Pulse 2D corrigé en proportions réelles (anneau doux depuis le centre du pilier)
static void modePulse2D(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(80, (int)(dtMs * 2)));

  if (s_beatTriggered)
  {
    s_pulseR16 = 0;
    s_pulseHue += 37;
  }

  if (s_pulseR16 <= (uint16_t)((PILLAR_H + 2) * 16))
  {
    const uint8_t ringBright = (uint8_t)max(35, 255 - (int)(s_pulseR16 >> 1));
    // Proportions physiques : centre en x=1.5 (dx = 1 ou 3), y=8 (dy en pas de 16)
    for (uint8_t x = 0; x < PILLAR_W; x++)
    {
      const int16_t dx = (x == 0 || x == 3) ? 14 : 4; // écart horizontal plus fin que l'écart vertical
      for (uint8_t y = 0; y < PILLAR_H; y++)
      {
        const int16_t dy = abs((int16_t)y * 16 - (int16_t)((PILLAR_H / 2) * 16));
        const int16_t dist = dy + dx;
        const int16_t diff = abs(dist - (int16_t)s_pulseR16);
        if (diff < 24)
        {
          const uint8_t falloff = (uint8_t)((24 - diff) * 10); // profil doux en cloche
          const uint8_t v = gamma8(scale8(ringBright, falloff));
          pillarAdd(x, y, CHSV((uint8_t)(s_pulseHue + (dist >> 3)), 230, v));
        }
      }
    }
    s_pulseR16 += (uint16_t)(((uint32_t)9 * dtMs) / 16);
  }
  else
  {
    // Coeur respirant au centre quand aucun beat n'est en cours
    const uint8_t glow = gamma8(scale8(env, 140));
    pillarAdd(1, PILLAR_H / 2, CHSV(s_pulseHue, 215, glow));
    pillarAdd(2, PILLAR_H / 2, CHSV(s_pulseHue, 215, glow));
  }

  lineMirrorFromPillarHeight((uint8_t)(env >> 4), s_pulseHue);
  showLeds();
}

// Moteur de feu 2D avec physique cadencée (~18 Hz) + fondu temporel fluide à chaque frame (35–40 Hz)
static void stepFire2D(uint8_t cooling, uint8_t sparking, uint8_t baseBoost, bool boostBaseNow)
{
  const unsigned long now = millis();
  if (now - s_lastFireStepMs >= 52 || boostBaseNow)
  {
    if (now - s_lastFireStepMs >= 52)
    {
      s_lastFireStepMs = now;
      for (uint8_t x = 0; x < PILLAR_W; x++)
      {
        // 1. Refroidissement
        for (uint8_t y = 0; y < PILLAR_H; y++)
        {
          const uint8_t cool = random8(0, (uint8_t)(((cooling * 10) / PILLAR_H) + 2));
          s_heat[x][y] = qsub8(s_heat[x][y], cool);
        }

        // 2. Montée de la chaleur + diffusion douce entre bandes voisines
        for (int y = PILLAR_H - 1; y >= 2; y--)
        {
          const uint8_t leftX = (x > 0) ? (uint8_t)(x - 1) : x;
          const uint8_t rightX = (x + 1 < PILLAR_W) ? (uint8_t)(x + 1) : x;
          const uint16_t sum = (uint16_t)s_heat[x][y - 1] * 2 +
                               (uint16_t)s_heat[x][y - 2] +
                               (uint16_t)s_heat[leftX][y - 1] / 2 +
                               (uint16_t)s_heat[rightX][y - 1] / 2;
          s_heat[x][y] = (uint8_t)(sum / 4);
        }
        s_heat[x][1] = (uint8_t)(((uint16_t)s_heat[x][0] * 3 + s_heat[x][1]) >> 2);

        // 3. Étincelles à la base (y = 0..1)
        if (random8() < sparking)
        {
          const uint8_t y = random8(2);
          s_heat[x][y] = qadd8(s_heat[x][y], random8(baseBoost, 255));
        }
      }
    }

    if (boostBaseNow)
    {
      for (uint8_t x = 0; x < PILLAR_W; x++)
        s_heat[x][0] = qadd8(s_heat[x][0], 115);
    }
  }

  // Fondu temporel (nblend) entre les frames -> flammes soyeuses sans scintillement brutal
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t idx = scale8(s_heat[x][y], 235);
      const CRGB target = applyGamma(ColorFromPalette(kFirePalette, idx, 255, LINEARBLEND));
      pillarBlend(x, y, target, 115);
    }
  }
}

// Mode 6 : Flamme audio (feu 2D piloté par le volume et les beats)
static void modeSoundFire(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint8_t cooling = (uint8_t)map(env, 0, 255, 96, 30);
  const uint8_t sparking = (uint8_t)map(env, 0, 255, 42, 225);
  const uint8_t boost = (uint8_t)map(env, 0, 255, 85, 215);

  stepFire2D(cooling, sparking, boost, s_beatTriggered);
  lineMirrorFromPillarHeight((uint8_t)(env >> 4), 16);
  showLeds();
}

// Mode 7 : Cascade audio liquide (défilement vertical continu interpolé entre les lignes)
static void modeSoundWaterfall(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);

  // Vitesse de défilement proportionnelle au temps (~1 LED toutes les 45 ms)
  s_wfScroll16 += (uint16_t)(((uint32_t)dtMs * 16) / 45);
  while (s_wfScroll16 >= 16)
  {
    s_wfScroll16 -= 16;
    for (int y = PILLAR_H - 1; y >= 1; y--)
    {
      for (uint8_t x = 0; x < PILLAR_W; x++)
      {
        s_waterfall[x][y] = s_waterfall[x][y - 1];
        s_waterfall[x][y].nscale8(236);
      }
    }

    const uint8_t hue = (uint8_t)(172 - scale8(env, 172)); // bleu -> cyan -> ambre -> rouge
    for (uint8_t x = 0; x < PILLAR_W; x++)
    {
      const uint8_t v = (x == 1 || x == 2) ? env : scale8(env, 195);
      CRGB c = (v > 10) ? applyGamma(CHSV((uint8_t)(hue + x * 5), 230, v)) : CRGB(1, 2, 6);
      if (s_beatTriggered && (x == 1 || x == 2))
        c = CRGB(255, 225, 175);
      s_waterfall[x][0] = c;
    }
  }

  // Rendu interpolé entre y et y-1 selon s_wfScroll16 (0..15) -> glissement liquide !
  const fract8 frac = (fract8)(s_wfScroll16 << 4);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    pillarSet(x, 0, s_waterfall[x][0]);
    for (uint8_t y = 1; y < PILLAR_H; y++)
    {
      pillarSet(x, y, blend(s_waterfall[x][y], s_waterfall[x][y - 1], frac));
    }
  }

  lineMirrorFromPillarHeight((uint8_t)(env >> 4), 160);
  showLeds();
}

// Mode 8 : Scanner vertical à mouvement pendulaire cosinus (ralentit doucement en haut/bas)
static void modeScanner(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(85, (int)(dtMs * 2)));

  // Phase sinusoïdale continue -> mouvement organique sans rebond sec
  const uint16_t speed = (uint16_t)(18 + (env >> 3));
  s_scanPhase16 += (uint16_t)(((uint32_t)speed * dtMs) / 8);
  const uint8_t s = sin8((uint8_t)(s_scanPhase16 >> 8));
  const int16_t pos16 = (int16_t)(((uint32_t)s * ((PILLAR_H - 1) * 16)) / 255);

  const uint8_t hue = (uint8_t)(s_timeAccumMs / 45 + (pos16 >> 4) * 4);
  const uint8_t val = (uint8_t)max(115, (int)env);

  pillarAddRowSubpixel(pos16, applyGamma(CHSV(hue, 225, val)));
  lineMirrorFromPillarHeight((uint8_t)(pos16 >> 4), hue);
  showLeds();
}

// Mode 9 : Aurore audio (rideaux 2D inoise8 qui accélèrent et pulsent avec la musique)
static void modeAurora(uint16_t dtMs)
{
  static uint32_t t16 = 0;
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  t16 += (uint32_t)dtMs * (uint32_t)(2 + (env >> 4));
  const uint16_t t = (uint16_t)(t16 >> 4);

  const uint8_t bright = (uint8_t)map(env, 0, 255, 70, 255);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t n = inoise8((uint16_t)x * 52, (uint16_t)y * 26 - t);
      pillarSet(x, y, applyGamma(ColorFromPalette(kAuroraPalette, n, bright, LINEARBLEND)));
    }
  }

  lineMirrorFromPillarHeight((uint8_t)(env >> 4), 110);
  showLeds();
}

// Mode 10 : Éclairs doux (barres horizontales sub-pixel douces sur les beats + fond nuit)
static void modeBeatFlash(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(75, (int)(dtMs * 2)));

  for (uint8_t i = 0; i < NUM_LEDS; i++)
  {
    if (leds[i].getAverageLight() < 5)
      leds[i] = CRGB(1, 2, 7);
  }

  if (s_beatTriggered)
  {
    const int16_t y16 = (int16_t)random8(2, PILLAR_H - 2) * 16 + random8(16);
    const uint8_t hue = random8();
    pillarAddRowSubpixel(y16, applyGamma(CHSV(hue, 185, 255)));
    pillarAddRowSubpixel(y16 - 16, applyGamma(CHSV(hue, 210, 110)));
    pillarAddRowSubpixel(y16 + 16, applyGamma(CHSV(hue, 210, 110)));
  }
  else if (env > 55 && random8() < 40)
  {
    pillarAdd(random8(PILLAR_W), random8(PILLAR_H),
              applyGamma(CHSV((uint8_t)(s_timeAccumMs / 35), 200, scale8(env, 150))));
  }

  lineMirrorFromPillarHeight((uint8_t)(env >> 4), (uint8_t)(s_timeAccumMs / 30));
  showLeds();
}

// Mode 11 : Égaliseur 4 bandes (4 réponses temporelles distinctes + crêtes indépendantes)
static void modeEq4Bands(uint16_t dtMs)
{
  const uint16_t p2p = samplePeakToPeak();
  const uint8_t env = updateAudioEnvelope(p2p, dtMs);
  const uint16_t rawTarget = (uint16_t)(((uint32_t)env * ((PILLAR_H - 1) * 16 + 15)) / 255);

  // 4 dynamiques distinctes : col 0 = punch/basses, col 1 = rapide, col 2 = moyen, col 3 = soutenu
  const uint16_t t0 = s_beatTriggered ? (uint16_t)((PILLAR_H - 1) * 16 + 12) : (uint16_t)((rawTarget * 15) >> 4);
  const uint16_t t1 = rawTarget;
  const uint16_t t2 = (uint16_t)((rawTarget * 13) >> 4);
  const uint16_t t3 = (uint16_t)((rawTarget * 11) >> 4);
  const uint16_t targets[4] = {t0, t1, t2, t3};
  const uint8_t decays[4] = {6, 4, 3, 2};
  const uint8_t hues[4] = {155, 195, 230, 28}; // cyan -> violet -> magenta -> or

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    if (targets[x] > s_eqEnv16[x])
      s_eqEnv16[x] = (uint16_t)(s_eqEnv16[x] + (((targets[x] - s_eqEnv16[x]) * 11) >> 4));
    else
      s_eqEnv16[x] = (uint16_t)(s_eqEnv16[x] - (((s_eqEnv16[x] - targets[x]) * decays[x]) >> 4));

    drawSmoothColumn(x, s_eqEnv16[x], true, hues[x]);

    if ((int16_t)s_eqEnv16[x] >= s_eqPeak16[x])
      s_eqPeak16[x] = (int16_t)s_eqEnv16[x];
    else if (s_eqPeak16[x] > 0)
      s_eqPeak16[x] = max(0, (int)s_eqPeak16[x] - (int)max(1, (int)(dtMs / 10)));

    if (s_eqPeak16[x] > 6)
      pillarAddSubpixelY(x, s_eqPeak16[x], CRGB(255, 240, 215));
  }
  showLeds();
}

// Mode 12 : Spirale 3D audio (double hélice qui accélère et s'illumine avec la musique)
static void modeAudioSpiral(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint16_t speed = (uint16_t)(16 + (env >> 2) + (s_beatTriggered ? 60 : 0));
  s_spiralPhase16 += (uint16_t)(((uint32_t)speed * dtMs) / 8);
  const uint8_t phase = (uint8_t)(s_spiralPhase16 >> 8);
  const uint8_t baseHue = (uint8_t)(s_timeAccumMs / 55);
  const uint8_t bright = (uint8_t)map(env, 0, 255, 75, 255);

  for (uint8_t y = 0; y < PILLAR_H; y++)
  {
    for (uint8_t x = 0; x < PILLAR_W; x++)
    {
      const uint8_t a1 = (uint8_t)(y * 18 - phase + x * 64);
      const uint8_t a2 = (uint8_t)(a1 + 128);
      const uint8_t w1 = gamma8(sin8(a1));
      const uint8_t w2 = gamma8(sin8(a2));
      CRGB c = CHSV((uint8_t)(baseHue + y * 5), 235, scale8(w1, bright));
      c += CHSV((uint8_t)(baseHue + 120 + y * 5), 220, scale8(w2, scale8(bright, 200)));
      pillarSet(x, y, c);
    }
  }
  showLeds();
}

// Mode 13 : Comètes audio (tirs lumineux montants/descendants avec longue traînée sur les beats)
static void modeAudioComets(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(75, (int)(dtMs * 2)));

  if (s_beatTriggered || (env > 95 && random8() < 35))
  {
    for (uint8_t i = 0; i < 8; i++)
    {
      if (!s_parts[i].active)
      {
        const bool up = (random8(2) == 0);
        s_parts[i].active = true;
        s_parts[i].x = random8(PILLAR_W);
        s_parts[i].y16 = up ? 0 : (int16_t)((PILLAR_H - 1) * 16);
        s_parts[i].vy16 = up ? (int16_t)random8(9, 16) : -(int16_t)random8(9, 16);
        s_parts[i].hue = (uint8_t)(s_timeAccumMs / 25 + random8(40));
        s_parts[i].bright = 255;
        break;
      }
    }
  }

  for (uint8_t i = 0; i < 8; i++)
  {
    if (!s_parts[i].active)
      continue;
    pillarAddSubpixelY(s_parts[i].x, s_parts[i].y16, applyGamma(CHSV(s_parts[i].hue, 200, s_parts[i].bright)));
    s_parts[i].y16 += (int16_t)(((int32_t)s_parts[i].vy16 * dtMs) / 16);
    if (s_parts[i].y16 < -16 || s_parts[i].y16 > (int16_t)(PILLAR_H * 16))
      s_parts[i].active = false;
  }
  showLeds();
}

// Mode 14 : Pluie Matrix audio (vitesse & éclat des gouttes pilotés par la musique)
static void modeAudioMatrix(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(65, (int)(dtMs + 10)));

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    if (!s_drops[x].active)
    {
      if (s_beatTriggered || random8() < (uint8_t)(18 + (env >> 2)))
      {
        s_drops[x].active = true;
        s_drops[x].y16 = (int16_t)((PILLAR_H - 1) * 16);
        s_drops[x].speed16 = (uint8_t)random8(5, 11);
        s_drops[x].hue = s_beatTriggered ? 132 : 96; // cyan sur beat, vert matrix sinon
        s_drops[x].bright = (uint8_t)max(150, (int)env);
      }
    }
    else
    {
      const uint8_t boost = (uint8_t)(s_drops[x].speed16 + (env >> 5));
      s_drops[x].y16 -= (int16_t)(((int32_t)boost * dtMs) / 16);
      pillarAddSubpixelY(x, s_drops[x].y16, CHSV(s_drops[x].hue, 120, s_drops[x].bright));
      pillarAddSubpixelY(x, s_drops[x].y16 + 14, applyGamma(CHSV(s_drops[x].hue, 240, scale8(s_drops[x].bright, 180))));
      if (s_drops[x].y16 < -16)
        s_drops[x].active = false;
    }
  }
  showLeds();
}

// Helper Feux d'artifice (partagé Déco + Son)
static void stepFireworks(uint16_t dtMs, bool triggerNow)
{
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(65, (int)(dtMs * 2)));

  if (!s_fwRocketActive && triggerNow)
  {
    s_fwRocketActive = true;
    s_fwRocketX = random8(PILLAR_W);
    s_fwRocketY16 = 0;
    s_fwRocketVy16 = (int16_t)random8(13, 18);
    s_fwRocketHue = random8();
  }

  if (s_fwRocketActive)
  {
    pillarAddSubpixelY(s_fwRocketX, s_fwRocketY16, CRGB(255, 220, 140));
    s_fwRocketY16 += (int16_t)(((int32_t)s_fwRocketVy16 * dtMs) / 16);
    if (s_fwRocketVy16 > 3)
      s_fwRocketVy16 -= (int16_t)max(1, (int)(dtMs / 24));

    if (s_fwRocketY16 >= (int16_t)((PILLAR_H - 4) * 16) || s_fwRocketVy16 <= 3)
    {
      // Explosion en 12 étincelles sur les 4 colonnes !
      s_fwRocketActive = false;
      for (uint8_t i = 0; i < 12; i++)
      {
        s_parts[i].active = true;
        s_parts[i].x = (uint8_t)(i % PILLAR_W);
        s_parts[i].y16 = s_fwRocketY16;
        s_parts[i].vy16 = (int16_t)random8(0, 14) - 6;
        s_parts[i].hue = (uint8_t)(s_fwRocketHue + random8(36));
        s_parts[i].bright = 255;
      }
      pillarFillRow((uint8_t)min((int)(s_fwRocketY16 >> 4), PILLAR_H - 1), CRGB(255, 240, 210));
    }
  }

  for (uint8_t i = 0; i < 12; i++)
  {
    if (!s_parts[i].active)
      continue;
    pillarAddSubpixelY(s_parts[i].x, s_parts[i].y16, applyGamma(CHSV(s_parts[i].hue, 220, s_parts[i].bright)));
    s_parts[i].y16 += (int16_t)(((int32_t)s_parts[i].vy16 * dtMs) / 18);
    s_parts[i].vy16 -= (int16_t)max(1, (int)(dtMs / 20)); // gravité
    s_parts[i].bright = scale8(s_parts[i].bright, (uint8_t)max(175, 255 - (int)(dtMs * 2)));
    if (s_parts[i].y16 < -16 || s_parts[i].bright < 14)
      s_parts[i].active = false;
  }
}

// Mode 15 : Feux d'artifice audio (chaque beat lance une fusée explosive !)
static void modeAudioFireworks(uint16_t dtMs)
{
  updateAudioEnvelope(samplePeakToPeak(), dtMs);
  stepFireworks(dtMs, s_beatTriggered);
  showLeds();
}

void runSoundMode()
{
  const uint16_t dtMs = stepDeltaMs();
  switch (activeMode % NB_MODE)
  {
  case 0: modeVuClassic(dtMs); break;
  case 1: modeVuSymmetric(dtMs); break;
  case 2: modeVuFourCols(dtMs); break;
  case 3: modeSoundRipples(false, dtMs); break;
  case 4: modeSoundRipples(true, dtMs); break;
  case 5: modePulse2D(dtMs); break;
  case 6: modeSoundFire(dtMs); break;
  case 7: modeSoundWaterfall(dtMs); break;
  case 8: modeScanner(dtMs); break;
  case 9: modeAurora(dtMs); break;
  case 10: modeBeatFlash(dtMs); break;
  case 11: modeEq4Bands(dtMs); break;
  case 12: modeAudioSpiral(dtMs); break;
  case 13: modeAudioComets(dtMs); break;
  case 14: modeAudioMatrix(dtMs); break;
  default: modeAudioFireworks(dtMs); break;
  }
}

// ############################################################################################################
//                                    8 MODES DÉCO / AMBIANCE (COIN DE LIT >1m)
// ############################################################################################################

// Déco 0 : Lueur de chevet (dégradé chaud bas->haut + respiration lente + gamma perceptuel)
static void ambBedsideGlow()
{
  const uint8_t breathe = beatsin8(3, 170, 255);
  const uint8_t sway = beatsin8(2, 0, 255);

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    const uint8_t colOffset = sin8((uint8_t)(sway + x * 48)) >> 4;
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t hue = (uint8_t)map(y, 0, PILLAR_H - 1, 16, 29);
      const uint8_t sat = (uint8_t)map(y, 0, PILLAR_H - 1, 235, 155);
      const uint8_t grad = (uint8_t)map(y, 0, PILLAR_H - 1, 180, 255);
      const uint8_t val = scale8(qsub8(grad, colOffset), breathe);
      pillarSet(x, y, applyGamma(CHSV(hue, sat, val)));
    }
  }
  showLeds();
}

// Déco 1 : Cheminée (feu 2D réaliste & soyeux grâce au fondu temporel nblend)
static void ambFireplace()
{
  stepFire2D(56, 120, 155, false);
  showLeds();
}

// Déco 2 : Aurore boréale (rideaux 2D émeraude / cyan / violet pilotés par le temps réel)
static void ambAuroraBorealis()
{
  const uint16_t t = (uint16_t)(s_timeAccumMs / 14);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t n = inoise8((uint16_t)x * 52, (uint16_t)y * 24 - t);
      const uint8_t v = (uint8_t)map(sin8((uint8_t)(y * 11 - (t >> 2) + x * 28)), 0, 255, 135, 250);
      pillarSet(x, y, applyGamma(ColorFromPalette(kAuroraPalette, n, v, LINEARBLEND)));
    }
  }
  showLeds();
}

// Déco 3 : Océan calme (houle 2D organique pilotée par le temps réel)
static void ambOceanWave()
{
  const uint8_t phase = (uint8_t)(s_timeAccumMs / 24);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t w1 = sin8((uint8_t)(y * 15 - phase + x * 26));
      const uint8_t w2 = sin8((uint8_t)(y * 9 + (phase >> 1) - x * 34));
      const uint8_t wave = (uint8_t)(((uint16_t)w1 + w2) >> 1);
      const uint8_t hue = (uint8_t)map(wave, 0, 255, 162, 124);
      const uint8_t sat = (uint8_t)map(wave, 0, 255, 245, 165);
      const uint8_t val = (uint8_t)map(wave, 0, 255, 65, 245);
      pillarSet(x, y, applyGamma(CHSV(hue, sat, val)));
    }
  }
  showLeds();
}

// Déco 4 : Coucher de soleil (dégradé architectural lent ambre -> corail -> indigo)
static void ambSunset()
{
  const uint8_t drift = beatsin8(2, 0, 34);
  const uint8_t breathe = beatsin8(3, 190, 255);

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t idx = (uint8_t)(map(y, 0, PILLAR_H - 1, 0, 128) + drift + x * 4);
      pillarSet(x, y, applyGamma(ColorFromPalette(kSunsetPalette, idx, breathe, LINEARBLEND)));
    }
  }
  showLeds();
}

// Déco 5 : Lucioles flottantes sub-pixel (dérivent lentement vers le haut sur fond bleu nuit)
static void ambFireflies(uint16_t dtMs)
{
  if (!s_fliesInit)
  {
    s_fliesInit = true;
    for (uint8_t i = 0; i < 6; i++)
    {
      s_flies[i].x = random8(PILLAR_W);
      s_flies[i].y16 = (uint16_t)random8(1, PILLAR_H - 2) * 16;
      s_flies[i].vy = (int8_t)random8(1, 3);
      s_flies[i].phase16 = (uint16_t)random16();
      s_flies[i].speed16 = (uint16_t)random8(9, 18);
      s_flies[i].hue = random8(24, 44);
    }
  }

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t nightVal = (uint8_t)map(y, 0, PILLAR_H - 1, 14, 30);
      pillarSet(x, y, applyGamma(CHSV(164, 225, nightVal)));
    }
  }

  for (uint8_t i = 0; i < 6; i++)
  {
    const uint16_t prev = s_flies[i].phase16;
    s_flies[i].phase16 += (uint16_t)(s_flies[i].speed16 * dtMs);

    // Légère dérive verticale continue (sub-pixel)
    if (s_flies[i].y16 + s_flies[i].vy < (uint16_t)((PILLAR_H - 1) * 16))
      s_flies[i].y16 += (uint16_t)(((uint32_t)s_flies[i].vy * dtMs) / 60);

    if (s_flies[i].phase16 < prev)
    {
      s_flies[i].x = random8(PILLAR_W);
      s_flies[i].y16 = (uint16_t)random8(1, PILLAR_H - 3) * 16;
      s_flies[i].vy = (int8_t)random8(1, 3);
      s_flies[i].speed16 = (uint16_t)random8(9, 18);
      s_flies[i].hue = random8(24, 44);
    }

    // Courbe douce 0 -> 255 -> 0
    const uint8_t glow = gamma8(sin8((uint8_t)(s_flies[i].phase16 >> 9)));
    const CRGB c = CHSV(s_flies[i].hue, 180, glow);
    pillarAddSubpixelY(s_flies[i].x, (int16_t)s_flies[i].y16, c);
  }

  showLeds();
}

// Déco 6 : Lampe à lave (3 bulles 2D aux vraies proportions physiques du pilier >1 m)
static void ambLavaLamp()
{
  const int16_t b0y = beatsin8(3, 16, (PILLAR_H - 2) * 16);
  const int16_t b1y = beatsin8(4, 16, (PILLAR_H - 2) * 16, 0, 85);
  const int16_t b2y = beatsin8(2, 16, (PILLAR_H - 2) * 16, 0, 170);
  // Coordonnées horizontales mises à l'échelle physique (~0..30 vs 0..256 en vertical)
  const int16_t b0x = beatsin8(2, 0, (PILLAR_W - 1) * 10);
  const int16_t b1x = beatsin8(3, 0, (PILLAR_W - 1) * 10, 0, 128);
  const int16_t b2x = beatsin8(2, 0, (PILLAR_W - 1) * 10, 0, 64);

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    const int16_t px = x * 10;
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const int16_t py = y * 16;
      const int16_t d0 = abs(px - b0x) + abs(py - b0y);
      const int16_t d1 = abs(px - b1x) + abs(py - b1y);
      const int16_t d2 = abs(px - b2x) + abs(py - b2y);

      const uint8_t e0 = (d0 < 78) ? (uint8_t)((78 - d0) * 3) : 0;
      const uint8_t e1 = (d1 < 68) ? (uint8_t)((68 - d1) * 3) : 0;
      const uint8_t e2 = (d2 < 86) ? (uint8_t)((86 - d2) * 2) : 0;
      const uint8_t energy = qadd8(qadd8(e0, e1), e2);

      pillarSet(x, y, applyGamma(ColorFromPalette(kLavaPalette, energy, 240, LINEARBLEND)));
    }
  }
  showLeds();
}

// Déco 7 : Spectre lent (arc-en-ciel satiné en diagonale piloté par le temps réel)
static void ambSpectrum()
{
  const uint8_t baseHue = (uint8_t)(s_timeAccumMs / 50);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t h = (uint8_t)(baseHue + y * 6 + x * 12);
      pillarSet(x, y, applyGamma(CHSV(h, 195, 230)));
    }
  }
  showLeds();
}

// Déco 8 : Pluie d'orage (gouttes sub-pixel bleu-cyan + éclairs rares en haut du pilier)
static void ambStormRain(uint16_t dtMs)
{
  // Fond nuit ardoise profonde
  for (uint8_t i = 0; i < NUM_LEDS; i++)
    nblend(leds[i], CRGB(2, 4, 12), 55);

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    if (!s_drops[x].active)
    {
      if (random8() < 26)
      {
        s_drops[x].active = true;
        s_drops[x].y16 = (int16_t)((PILLAR_H - 1) * 16);
        s_drops[x].speed16 = (uint8_t)random8(4, 9);
        s_drops[x].hue = (uint8_t)random8(138, 162);
        s_drops[x].bright = (uint8_t)random8(140, 235);
      }
    }
    else
    {
      s_drops[x].y16 -= (int16_t)(((int32_t)s_drops[x].speed16 * dtMs) / 18);
      pillarAddSubpixelY(x, s_drops[x].y16, applyGamma(CHSV(s_drops[x].hue, 180, s_drops[x].bright)));
      pillarAddSubpixelY(x, s_drops[x].y16 + 12, applyGamma(CHSV(s_drops[x].hue, 220, scale8(s_drops[x].bright, 110))));
      if (s_drops[x].y16 < -16)
        s_drops[x].active = false;
    }
  }

  // Éclairs doux occasionnels dans le haut du pilier
  if (s_lightningFlash == 0 && random16(500) < 3)
    s_lightningFlash = 220;

  if (s_lightningFlash > 0)
  {
    const CRGB bolt = CRGB(scale8(210, s_lightningFlash), scale8(220, s_lightningFlash), s_lightningFlash);
    for (uint8_t y = PILLAR_H - 6; y < PILLAR_H; y++)
      pillarAddRow(y, bolt);
    s_lightningFlash = scale8(s_lightningFlash, 175);
    if (s_lightningFlash < 12)
      s_lightningFlash = 0;
  }
  showLeds();
}

// Déco 9 : Pluie Matrix (gouttes vert émeraude à tête brillante descendant sur les 4 colonnes)
static void ambMatrixRain(uint16_t dtMs)
{
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(48, (int)(dtMs + 6)));

  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    if (!s_drops[x].active)
    {
      if (random8() < 22)
      {
        s_drops[x].active = true;
        s_drops[x].y16 = (int16_t)((PILLAR_H - 1) * 16);
        s_drops[x].speed16 = (uint8_t)random8(3, 8);
        s_drops[x].bright = (uint8_t)random8(170, 255);
      }
    }
    else
    {
      s_drops[x].y16 -= (int16_t)(((int32_t)s_drops[x].speed16 * dtMs) / 20);
      pillarAddSubpixelY(x, s_drops[x].y16, CHSV(98, 90, s_drops[x].bright)); // tête blanc-vert
      pillarAddSubpixelY(x, s_drops[x].y16 + 14, applyGamma(CHSV(96, 245, s_drops[x].bright)));
      if (s_drops[x].y16 < -16)
        s_drops[x].active = false;
    }
  }
  showLeds();
}

// Déco 10 : Hélice ADN 3D (double spirale tournante sur les 4 colonnes × 17 LEDs)
static void ambDnaHelix()
{
  const uint8_t phase = (uint8_t)(s_timeAccumMs / 18);
  const uint8_t hueA = (uint8_t)(135 + (s_timeAccumMs / 180));
  const uint8_t hueB = (uint8_t)(hueA + 108);

  for (uint8_t y = 0; y < PILLAR_H; y++)
  {
    for (uint8_t x = 0; x < PILLAR_W; x++)
    {
      const uint8_t a1 = (uint8_t)(y * 18 - phase + x * 64);
      const uint8_t a2 = (uint8_t)(a1 + 128);
      const uint8_t w1 = gamma8(sin8(a1));
      const uint8_t w2 = gamma8(sin8(a2));
      CRGB c = CHSV(hueA, 225, w1);
      c += CHSV(hueB, 225, w2);
      // Barreaux subtils tous les 3 étages
      if ((y % 3) == 0)
        c += CHSV((uint8_t)(hueA + 54), 160, 24);
      pillarSet(x, y, c);
    }
  }
  showLeds();
}

// Déco 11 : Nébuleuse cosmique (nuages 2D violet/magenta + étoiles scintillantes)
static void ambCosmicNebula()
{
  const uint16_t t = (uint16_t)(s_timeAccumMs / 24);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t n = inoise8((uint16_t)x * 48 + (t >> 1), (uint16_t)y * 22 - t);
      const uint8_t v = (uint8_t)map(n, 0, 255, 80, 235);
      pillarSet(x, y, applyGamma(ColorFromPalette(kNebulaPalette, n, v, LINEARBLEND)));
    }
  }
  // Quelques étoiles qui scintillent doucement
  for (uint8_t s = 0; s < 4; s++)
  {
    const uint8_t sx = s;
    const uint8_t sy = (uint8_t)((s * 5 + 2) % PILLAR_H);
    const uint8_t tw = gamma8(sin8((uint8_t)(s_timeAccumMs / (14 + s * 5) + s * 67)));
    pillarAdd(sx, sy, CRGB(tw, tw, min(255, (int)tw + 20)));
  }
  showLeds();
}

// Déco 12 : Flamme plasma bleue (feu 2D électrique bleu / cyan / violet)
static void ambBluePlasma()
{
  const unsigned long now = millis();
  if (now - s_lastFireStepMs >= 50)
  {
    s_lastFireStepMs = now;
    for (uint8_t x = 0; x < PILLAR_W; x++)
    {
      for (uint8_t y = 0; y < PILLAR_H; y++)
        s_heat[x][y] = qsub8(s_heat[x][y], random8(0, 35));
      for (int y = PILLAR_H - 1; y >= 2; y--)
      {
        const uint8_t lx = (x > 0) ? (uint8_t)(x - 1) : x;
        const uint8_t rx = (x + 1 < PILLAR_W) ? (uint8_t)(x + 1) : x;
        s_heat[x][y] = (uint8_t)(((uint16_t)s_heat[x][y - 1] * 2 + s_heat[x][y - 2] +
                                  s_heat[lx][y - 1] / 2 + s_heat[rx][y - 1] / 2) / 4);
      }
      s_heat[x][1] = (uint8_t)(((uint16_t)s_heat[x][0] * 3 + s_heat[x][1]) >> 2);
      if (random8() < 130)
        s_heat[x][random8(2)] = qadd8(s_heat[x][random8(2)], random8(155, 255));
    }
  }
  for (uint8_t x = 0; x < PILLAR_W; x++)
    for (uint8_t y = 0; y < PILLAR_H; y++)
      pillarBlend(x, y, applyGamma(ColorFromPalette(kPlasmaFirePalette, scale8(s_heat[x][y], 235), 255, LINEARBLEND)), 110);
  showLeds();
}

// Déco 13 : Forêt enchantée (canopée émeraude-or + spores lumineuses qui montent)
static void ambEnchantedForest(uint16_t dtMs)
{
  const uint8_t sway = (uint8_t)(s_timeAccumMs / 32);
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      const uint8_t ray = sin8((uint8_t)(y * 10 - sway + x * 42));
      const uint8_t hue = (uint8_t)map(y, 0, PILLAR_H - 1, 108, 76); // émeraude bas -> vert doré haut
      const uint8_t val = (uint8_t)map(ray, 0, 255, 65, 210);
      pillarSet(x, y, applyGamma(CHSV(hue, 220, val)));
    }
  }
  // 4 spores dorées/turquoise montant doucement
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    if (!s_drops[x].active)
    {
      if (random8() < 16)
      {
        s_drops[x].active = true;
        s_drops[x].y16 = 0;
        s_drops[x].speed16 = (uint8_t)random8(2, 5);
        s_drops[x].hue = (random8(2) == 0) ? 42 : 124; // or ou turquoise
        s_drops[x].bright = 240;
      }
    }
    else
    {
      s_drops[x].y16 += (int16_t)(((int32_t)s_drops[x].speed16 * dtMs) / 28);
      pillarAddSubpixelY(x, s_drops[x].y16, CHSV(s_drops[x].hue, 150, s_drops[x].bright));
      if (s_drops[x].y16 > (int16_t)(PILLAR_H * 16))
        s_drops[x].active = false;
    }
  }
  showLeds();
}

// Déco 14 : Respiration Zen (cohérence cardiaque : 4 s montée douce, 6 s descente calme)
static void ambZenBreath()
{
  const uint32_t cycle = s_timeAccumMs % 10000UL; // 10 secondes
  uint8_t level = 0;
  if (cycle < 4000UL)
  {
    // Inspiration 4 s : courbe sinusoïdale douce 0 -> 255
    const uint8_t p = (uint8_t)((cycle * 128UL) / 4000UL);
    level = (uint8_t)(128 - cos8(p) / 2); // 0..255
    level = ease8InOutQuad((uint8_t)((cycle * 255UL) / 4000UL));
  }
  else
  {
    // Expiration 6 s : descente très calme 255 -> 0
    level = (uint8_t)(255 - ease8InOutQuad((uint8_t)(((cycle - 4000UL) * 255UL) / 6000UL)));
  }

  const uint16_t heightSub = (uint16_t)(24 + (((uint32_t)level * ((PILLAR_H - 2) * 16)) / 255));
  const uint8_t hue = (uint8_t)map(level, 0, 255, 16, 32); // ambre profond -> pêche chaud
  for (uint8_t x = 0; x < PILLAR_W; x++)
  {
    const uint8_t full = (uint8_t)(heightSub >> 4);
    const uint8_t frac = (uint8_t)((heightSub & 0x0F) << 4);
    for (uint8_t y = 0; y < PILLAR_H; y++)
    {
      CRGB c = applyGamma(CHSV((uint8_t)(hue + (y >> 1)), 195, 235));
      if (y < full)
        pillarSet(x, y, c);
      else if (y == full)
      {
        c.nscale8_video(gamma8(frac));
        pillarSet(x, y, c);
      }
      else
        pillarSet(x, y, CRGB(3, 1, 0));
    }
  }
  showLeds();
}

// Déco 15 : Feux d'artifice doux (fusées aléatoires toutes les ~1,8 s)
static void ambFireworks(uint16_t dtMs)
{
  const unsigned long now = millis();
  bool launch = false;
  if (!s_fwRocketActive && now >= s_fwNextMs)
  {
    launch = true;
    s_fwNextMs = now + random16(1400, 2800);
  }
  stepFireworks(dtMs, launch);
  showLeds();
}

void runAmbientMode()
{
  static unsigned long lastFrame = 0;
  const unsigned long now = millis();
#if defined(ARDUINO_ARCH_ESP32)
  const unsigned minMs = 16;
#else
  const unsigned minMs = 28; // ~35 FPS fluides sur NodeMCU avec WS2812 seul
#endif
  if (now - lastFrame < minMs)
    return;
  lastFrame = now;

  const uint16_t dtMs = stepDeltaMs();

  switch (ambientMode % NB_AMBIENT)
  {
  case 0: ambBedsideGlow(); break;
  case 1: ambFireplace(); break;
  case 2: ambAuroraBorealis(); break;
  case 3: ambOceanWave(); break;
  case 4: ambSunset(); break;
  case 5: ambFireflies(dtMs); break;
  case 6: ambLavaLamp(); break;
  case 7: ambSpectrum(); break;
  case 8: ambStormRain(dtMs); break;
  case 9: ambMatrixRain(dtMs); break;
  case 10: ambDnaHelix(); break;
  case 11: ambCosmicNebula(); break;
  case 12: ambBluePlasma(); break;
  case 13: ambEnchantedForest(dtMs); break;
  case 14: ambZenBreath(); break;
  default: ambFireworks(dtMs); break;
  }
}

// ############################################################################################################
//                                 MODE DÉMO (SHOWCASE CURATÉ 12 EFFETS)
// ############################################################################################################

static const uint8_t kDemoIsSound[12] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0};
static const uint8_t kDemoIdx[12] = {0, 1, 11, 4, 5, 6, 7, 13, 15, 1, 10, 8};
static unsigned long s_demoStepStartMs = 0;

void demoJumpTo(uint8_t step)
{
  demoStep = (uint8_t)(step % NB_DEMO);
  s_demoStepStartMs = millis();
  resetAnimationState();
  fill_solid(leds, NUM_LEDS, CRGB::Black);
}

void demoAdvance(int8_t delta)
{
  int next = (int)demoStep + (int)delta;
  while (next < 0)
    next += NB_DEMO;
  demoJumpTo((uint8_t)(next % NB_DEMO));
}

void runDemoMode()
{
  const unsigned long now = millis();
  if (s_demoStepStartMs == 0)
    s_demoStepStartMs = now;

  const unsigned long durMs = (unsigned long)constrain((int)demoSec, 3, 15) * 1000UL;
  if ((now - s_demoStepStartMs) >= durMs)
    demoAdvance(1);

  const uint8_t step = (uint8_t)(demoStep % NB_DEMO);
  if (kDemoIsSound[step])
  {
    const uint8_t saved = activeMode;
    activeMode = kDemoIdx[step];
    runSoundMode();
    activeMode = saved;
  }
  else
  {
    const uint8_t saved = ambientMode;
    ambientMode = kDemoIdx[step];
    runAmbientMode();
    ambientMode = saved;
  }
}
