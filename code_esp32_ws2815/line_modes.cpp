#include <FastLED.h>
#include "line_layout.h"
#include "app_state.h"
#include "line_modes.h"
#include "power_utils.h"

extern CRGB leds[];

// --- Constantes audio (MAX9814 sur GPIO 34, ADC 10 bits 0..1023) ---
#define SAMPLE_WINDOW 10
#define INPUT_FLOOR 10
#define NSAMPLES 48

// --- État partagé des animations ---
static unsigned long s_lastFrameMs = 0;
static uint32_t s_timeAccumMs = 0;

// Audio : bruit de fond adaptatif + AGC doux + enveloppe + gravité des crêtes
static uint16_t s_noiseFloor16 = (INPUT_FLOOR << 4);
static uint16_t s_autoPeak16 = (220 << 4);
static uint16_t s_env16 = 0;
static int16_t s_peakPos16 = 0; // 0..255*16 (en pourcentage ou en LEDs×16 selon le mode)
static int16_t s_peakVel16 = 0;
static uint16_t s_peakHangMs = 0;

static uint16_t s_sampleRing[NSAMPLES];
static uint32_t s_sampleSum = 0;
static uint8_t s_sampleIdx = 0;
static int s_peakCount = 0;
static unsigned long s_lastBeatMs = 0;
static bool s_beatTriggered = false;

// Ondes horizontales sub-pixel partant du pilier (centre 29|53) vers gauche & droite
struct Ripple
{
  bool active;
  uint16_t dist16;   // distance en 1/16 de LED depuis le pilier (0..LEN_RIGHT*16)
  uint8_t speed16;   // vitesse en 1/16 de LED par 16 ms
  uint8_t hue;
  uint8_t brightness;
};
static Ripple s_ripples[5];

// Pulse 2D/1D depuis le pilier
static uint16_t s_pulseR16 = 0xFFFF;
static uint8_t s_pulseHue = 0;

// Feu 1D symétrique depuis le pilier (0 = pilier -> LEN_RIGHT-1 = bout droit)
static uint8_t s_heatL[LEN_LEFT];
static uint8_t s_heatR[LEN_RIGHT];
static unsigned long s_lastFireStepMs = 0;

// Cascade liquide partant du pilier vers gauche et droite
static CRGB s_wfL[LEN_LEFT];
static CRGB s_wfR[LEN_RIGHT];
static uint16_t s_wfScroll16 = 0;

// Lucioles sub-pixel sur les 82 LEDs
struct Firefly
{
  uint16_t pos16;   // 0..(NUM_LEDS-1)*16
  int8_t vx;        // légère dérive gauche/droite
  uint16_t phase16;
  uint16_t speed16;
  uint8_t hue;
};
static Firefly s_flies[10];
static bool s_fliesInit = false;

// Scanner pendulaire sur toute la longueur (0..81)
static uint16_t s_scanPhase16 = 0;

// --- Palettes identiques au pilier NodeMCU pour une symbiose visuelle parfaite ---
static const CRGBPalette16 kFirePalette(
    CRGB(0, 0, 0), CRGB(32, 3, 0), CRGB(105, 10, 0), CRGB(175, 28, 0),
    CRGB(225, 60, 0), CRGB(255, 105, 6), CRGB(255, 155, 20), CRGB(255, 200, 65),
    CRGB(255, 230, 130), CRGB(255, 245, 190), CRGB(255, 200, 65), CRGB(255, 130, 12),
    CRGB(200, 42, 0), CRGB(125, 14, 0), CRGB(48, 4, 0), CRGB(0, 0, 0));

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
//                            HELPERS GÉOMÉTRIE 29|53, GAMMA & SUB-PIXEL (×16)
// ############################################################################################################

static inline uint8_t gamma8(uint8_t x) { return scale8_video(x, x); }

static inline CRGB applyGamma(CRGB c)
{
  c.r = gamma8(c.r);
  c.g = gamma8(c.g);
  c.b = gamma8(c.b);
  return c;
}

// Accès depuis le pilier (0 = contre le pilier) :
//   Côté gauche : d = 0..28 -> wireIndex = 28 - d
//   Côté droit  : d = 0..52 -> wireIndex = 29 + d
static inline void setLeft(int d, CRGB c)
{
  if (d >= 0 && d < LEN_LEFT)
    leds[(LEN_LEFT - 1) - d] = c;
}

static inline void setRight(int d, CRGB c)
{
  if (d >= 0 && d < LEN_RIGHT)
    leds[LEN_LEFT + d] = c;
}

static inline void addLeft(int d, CRGB c)
{
  if (d >= 0 && d < LEN_LEFT)
    leds[(LEN_LEFT - 1) - d] += c;
}

static inline void addRight(int d, CRGB c)
{
  if (d >= 0 && d < LEN_RIGHT)
    leds[LEN_LEFT + d] += c;
}

static inline void blendLeft(int d, CRGB c, fract8 amt)
{
  if (d >= 0 && d < LEN_LEFT)
    nblend(leds[(LEN_LEFT - 1) - d], c, amt);
}

static inline void blendRight(int d, CRGB c, fract8 amt)
{
  if (d >= 0 && d < LEN_RIGHT)
    nblend(leds[LEN_LEFT + d], c, amt);
}

// Ajoute une couleur en sub-pixel sur l'index filaire 0..81
static void addWireSubpixel(int16_t pos16, CRGB color)
{
  if (pos16 < -15 || pos16 > (int16_t)((NUM_LEDS - 1) * 16 + 15))
    return;
  const int16_t i0 = (pos16 >= 0) ? (pos16 >> 4) : -1;
  const uint8_t frac = (uint8_t)((pos16 - (i0 << 4)) << 4);
  if (i0 >= 0 && i0 < NUM_LEDS)
  {
    CRGB c0 = color;
    c0.nscale8_video((uint8_t)(255 - frac));
    leds[i0] += c0;
  }
  const int16_t i1 = i0 + 1;
  if (i1 >= 0 && i1 < NUM_LEDS && frac > 0)
  {
    CRGB c1 = color;
    c1.nscale8_video(frac);
    leds[i1] += c1;
  }
}

// Ajoute une couleur symétriquement à distance dist16 (en 1/16 de LED) du pilier (gauche & droite)
static void addFromCenterSubpixel(int16_t dist16, CRGB color)
{
  if (dist16 < 0)
    return;
  const int16_t d0 = dist16 >> 4;
  const uint8_t frac = (uint8_t)((dist16 & 0x0F) << 4);

  CRGB c0 = color;
  c0.nscale8_video((uint8_t)(255 - frac));
  CRGB c1 = color;
  c1.nscale8_video(frac);

  addLeft(d0, c0);
  addRight(d0, c0);
  if (frac > 0)
  {
    addLeft(d0 + 1, c1);
    addRight(d0 + 1, c1);
  }
}

static uint16_t stepDeltaMs()
{
  const unsigned long now = millis();
  unsigned long dt = (s_lastFrameMs == 0) ? 16 : (now - s_lastFrameMs);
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
  s_peakPos16 = 0;
  s_peakVel16 = 0;
  s_peakHangMs = 0;
  s_beatTriggered = false;
  s_pulseR16 = 0xFFFF;
  for (uint8_t i = 0; i < 5; i++)
    s_ripples[i].active = false;
  ::memset(s_heatL, 0, sizeof(s_heatL));
  ::memset(s_heatR, 0, sizeof(s_heatR));
  for (int i = 0; i < LEN_LEFT; i++)
    s_wfL[i] = CRGB::Black;
  for (int i = 0; i < LEN_RIGHT; i++)
    s_wfR[i] = CRGB::Black;
  s_wfScroll16 = 0;
}

// ############################################################################################################
//                            ACQUISITION MAX9814, AUTO-CALIBRATION & AGC DOUX
// ############################################################################################################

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

  s_sampleSum = 0;
  for (uint8_t i = 0; i < NSAMPLES; i++)
  {
    s_sampleRing[i] = avgNoise;
    s_sampleSum += avgNoise;
  }
  s_sampleIdx = 0;
  sampleavg = avgNoise;
  lastMicPeak = avgNoise;

  Serial.printf("Calib MAX9814 boot: bruit=%u floor=%u ceiling=%u beat=%u\n",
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
    yield();
  }

  const uint16_t p2p = (signalMax > signalMin) ? (uint16_t)(signalMax - signalMin) : 0;
  lastMicPeak = (int)p2p;

  const uint16_t p2p16 = (uint16_t)(p2p << 4);
  if (p2p16 < s_noiseFloor16)
    s_noiseFloor16 = (uint16_t)((s_noiseFloor16 * 7 + p2p16) >> 3);
  else if (p2p < (uint16_t)(inputCeiling / 4) && s_noiseFloor16 < (uint16_t)(160 << 4))
    s_noiseFloor16++;
  if (s_noiseFloor16 < (INPUT_FLOOR << 4))
    s_noiseFloor16 = (INPUT_FLOOR << 4);

  const uint16_t minAuto16 = (uint16_t)(((s_noiseFloor16 >> 4) + 80) << 4);
  if (p2p16 > s_autoPeak16)
    s_autoPeak16 = (uint16_t)((s_autoPeak16 * 3 + p2p16) >> 2);
  else if (s_autoPeak16 > minAuto16)
    s_autoPeak16 = (uint16_t)(s_autoPeak16 - max((uint16_t)1, (uint16_t)((s_autoPeak16 - minAuto16) >> 7)));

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

static uint8_t updateAudioEnvelope(uint16_t p2p, uint16_t dtMs)
{
  const uint16_t floorVal = (uint16_t)((s_noiseFloor16 >> 4) + 6);
  const uint16_t effCeiling = (uint16_t)min((int)inputCeiling, max((int)floorVal + 75, (int)(s_autoPeak16 >> 4)));
  uint16_t target = 0;
  if (p2p > floorVal)
  {
    const uint32_t span = (uint32_t)max((int)effCeiling - (int)floorVal, 45);
    uint32_t norm = (uint32_t)(p2p - floorVal) * 255UL / span;
    if (norm > 255)
      norm = 255;
    const uint16_t curved = (uint16_t)((norm * norm) >> 8);
    target = (uint16_t)((norm * 2 + curved) / 3);
  }

  const uint16_t target16 = (uint16_t)(target << 4);
  if (target16 > s_env16)
  {
    s_env16 = (uint16_t)(s_env16 + (((target16 - s_env16) * 11) >> 4));
  }
  else
  {
    const uint16_t decayFactor = (uint16_t)min((uint32_t)12, ((uint32_t)dtMs * 4) / 25 + 1);
    s_env16 = (uint16_t)(s_env16 - (((s_env16 - target16) * decayFactor) >> 4));
  }
  return (uint8_t)(s_env16 >> 4);
}

static void updatePeakGravity(int16_t current16, int16_t max16, uint16_t dtMs)
{
  if (current16 >= s_peakPos16)
  {
    s_peakPos16 = min(current16, max16);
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
    s_peakVel16 = (int16_t)min(36, (int)s_peakVel16 + (int)max(1, (int)(dtMs / 16)));
    s_peakPos16 -= (int16_t)((s_peakVel16 * (int)dtMs) / 30);
    if (s_peakPos16 < 0)
    {
      s_peakPos16 = 0;
      s_peakVel16 = 0;
    }
  }
}

// Dessine un bras (gauche ou droit) de longueur `len` avec remplissage sub-pixel `fillSub16`
static void drawArmSmooth(bool isRight, int len, uint16_t fillSub16, bool useHueShift, uint8_t hueShift)
{
  const int full = (int)(fillSub16 >> 4);
  const uint8_t frac = (uint8_t)((fillSub16 & 0x0F) << 4);

  for (int d = 0; d < len; d++)
  {
    const uint8_t pct = (uint8_t)((d * 255) / max(1, len - 1));
    CRGB c = useHueShift
                 ? applyGamma(CHSV((uint8_t)(hueShift + (pct >> 2)), 230, 255))
                 : applyGamma(CHSV((uint8_t)map(pct, 0, 255, 98, 0), 235, 255));

    if (d < full)
    {
      if (isRight) setRight(d, c); else setLeft(d, c);
    }
    else if (d == full && frac > 8)
    {
      c.nscale8_video(gamma8(frac));
      if (isRight) setRight(d, c); else setLeft(d, c);
    }
    else
    {
      if (isRight) setRight(d, CRGB::Black); else setLeft(d, CRGB::Black);
    }
  }
}

// ############################################################################################################
//                                    11 MODES SON (SYMBIOSE 29 | 53)
// ############################################################################################################

// Mode 0 : VU Classique (part du pilier vers les 2 extrémités proportionnellement + crêtes à gravité)
static void modeVuClassic(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint16_t subL = (uint16_t)(((uint32_t)env * ((LEN_LEFT - 1) * 16 + 15)) / 255);
  const uint16_t subR = (uint16_t)(((uint32_t)env * ((LEN_RIGHT - 1) * 16 + 15)) / 255);

  drawArmSmooth(false, LEN_LEFT, subL, false, 0);
  drawArmSmooth(true, LEN_RIGHT, subR, false, 0);

  updatePeakGravity((int16_t)(env << 4), (int16_t)(255 << 4), dtMs);
  if (s_peakPos16 > 16)
  {
    const uint8_t peakPct = (uint8_t)(s_peakPos16 >> 4);
    const int pL = (int)(((uint32_t)peakPct * (LEN_LEFT - 1)) / 255);
    const int pR = (int)(((uint32_t)peakPct * (LEN_RIGHT - 1)) / 255);
    setLeft(pL, CRGB(255, 225, 165));
    setRight(pR, CRGB(255, 225, 165));
  }
  showLeds();
}

// Mode 1 : VU Symétrique physique (même vitesse/distance des 2 côtés + teinte dérivante)
static void modeVuSymmetric(uint16_t dtMs)
{
  const uint8_t hueDrift = (uint8_t)(140 + (s_timeAccumMs / 90));
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint16_t subPhys = (uint16_t)(((uint32_t)env * ((LEN_RIGHT - 1) * 16 + 15)) / 255);

  drawArmSmooth(false, LEN_LEFT, min(subPhys, (uint16_t)(LEN_LEFT * 16)), true, hueDrift);
  drawArmSmooth(true, LEN_RIGHT, subPhys, true, hueDrift);

  updatePeakGravity((int16_t)subPhys, (int16_t)((LEN_RIGHT - 1) * 16), dtMs);
  if (s_peakPos16 > 8)
    addFromCenterSubpixel(s_peakPos16, CRGB(255, 230, 185));
  showLeds();
}

// Mode 2 : VU Relief (cœur rapide + extension retardée vers les extrémités)
static void modeVuRelief(uint16_t dtMs)
{
  static uint16_t slowEnv16 = 0;
  const uint8_t hueBase = (uint8_t)(155 + (s_timeAccumMs / 110));
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  const uint16_t fast16 = (uint16_t)(env << 4);
  slowEnv16 = (uint16_t)((slowEnv16 * 7 + fast16) >> 3);

  const uint16_t subL = (uint16_t)(((uint32_t)(slowEnv16 >> 4) * (LEN_LEFT * 16)) / 255);
  const uint16_t subR = (uint16_t)(((uint32_t)(slowEnv16 >> 4) * (LEN_RIGHT * 16)) / 255);
  drawArmSmooth(false, LEN_LEFT, subL, true, (uint8_t)(hueBase + 22));
  drawArmSmooth(true, LEN_RIGHT, subR, true, (uint8_t)(hueBase + 22));

  // Cœur plus vif proche du pilier
  const uint16_t coreL = (uint16_t)(((uint32_t)env * (LEN_LEFT * 10)) / 255);
  const uint16_t coreR = (uint16_t)(((uint32_t)env * (LEN_RIGHT * 10)) / 255);
  for (int d = 0; d < (int)(coreL >> 4) && d < LEN_LEFT; d++)
    addLeft(d, applyGamma(CHSV(hueBase, 210, 130)));
  for (int d = 0; d < (int)(coreR >> 4) && d < LEN_RIGHT; d++)
    addRight(d, applyGamma(CHSV(hueBase, 210, 130)));

  showLeds();
}

// Modes 3 & 4 : Ondes partant du pilier vers gauche et droite (avec ou sans étincelles)
static void modeSoundRipples(bool glitter, uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(80, (int)(dtMs * 2)));

  if (s_beatTriggered)
  {
    for (uint8_t i = 0; i < 5; i++)
    {
      if (!s_ripples[i].active)
      {
        s_ripples[i].active = true;
        s_ripples[i].dist16 = 0;
        s_ripples[i].speed16 = (uint8_t)random8(10, 17);
        s_ripples[i].hue = (uint8_t)(s_timeAccumMs / 35 + peakspersec * 17);
        s_ripples[i].brightness = (uint8_t)max((int)env, 180);
        break;
      }
    }
  }

  const uint8_t bgVal = gamma8(scale8(env, 38));
  if (bgVal > 1)
  {
    const CRGB bg = CHSV((uint8_t)(s_timeAccumMs / 65), 210, bgVal);
    for (int i = 0; i < NUM_LEDS; i++)
      leds[i] += bg;
  }

  for (uint8_t i = 0; i < 5; i++)
  {
    if (!s_ripples[i].active)
      continue;
    const CRGB col = applyGamma(CHSV(s_ripples[i].hue, 225, s_ripples[i].brightness));
    addFromCenterSubpixel((int16_t)s_ripples[i].dist16, col);
    if (s_ripples[i].dist16 >= 16)
    {
      CRGB trail = col;
      trail.nscale8(120);
      addFromCenterSubpixel((int16_t)(s_ripples[i].dist16 - 16), trail);
    }

    s_ripples[i].dist16 += (uint16_t)(((uint32_t)s_ripples[i].speed16 * dtMs) / 16);
    s_ripples[i].brightness = scale8(s_ripples[i].brightness, (uint8_t)max(185, 255 - (int)dtMs));
    if (s_ripples[i].dist16 > (uint16_t)(LEN_RIGHT * 16) || s_ripples[i].brightness < 12)
      s_ripples[i].active = false;
  }

  if (glitter && env > 28 && random8() < scale8(env, 190))
    leds[random8(NUM_LEDS)] += CRGB(255, 235, 190);

  showLeds();
}

// Mode 5 : Pulse depuis le pilier (onde de choc large sur chaque beat)
static void modePulse(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(75, (int)(dtMs * 2)));

  if (s_beatTriggered)
  {
    s_pulseR16 = 0;
    s_pulseHue += 37;
  }

  if (s_pulseR16 <= (uint16_t)((LEN_RIGHT + 4) * 16))
  {
    const uint8_t ringBright = (uint8_t)max(40, 255 - (int)(s_pulseR16 >> 2));
    for (int d = 0; d < LEN_RIGHT; d++)
    {
      const int16_t diff = abs((int16_t)(d * 16) - (int16_t)s_pulseR16);
      if (diff < 40)
      {
        const uint8_t falloff = (uint8_t)((40 - diff) * 6);
        const uint8_t v = gamma8(scale8(ringBright, falloff));
        const CRGB c = CHSV((uint8_t)(s_pulseHue + d * 2), 230, v);
        addRight(d, c);
        if (d < LEN_LEFT)
          addLeft(d, c);
      }
    }
    s_pulseR16 += (uint16_t)(((uint32_t)16 * dtMs) / 16);
  }
  else
  {
    const uint8_t glow = gamma8(scale8(env, 150));
    addLeft(0, CHSV(s_pulseHue, 215, glow));
    addRight(0, CHSV(s_pulseHue, 215, glow));
  }
  showLeds();
}

// Feu 1D symétrique depuis le pilier (utilisé par Cheminée Déco & Flamme Audio)
static void stepFire1D(uint8_t cooling, uint8_t sparking, uint8_t baseBoost, bool beatBoost)
{
  const unsigned long now = millis();
  if (now - s_lastFireStepMs >= 42 || beatBoost)
  {
    if (now - s_lastFireStepMs >= 42)
    {
      s_lastFireStepMs = now;
      // Bras gauche (29 LEDs)
      for (int i = 0; i < LEN_LEFT; i++)
        s_heatL[i] = qsub8(s_heatL[i], random8(0, (uint8_t)(((cooling * 10) / LEN_LEFT) + 2)));
      for (int i = LEN_LEFT - 1; i >= 2; i--)
        s_heatL[i] = (uint8_t)(((uint16_t)s_heatL[i - 1] * 2 + s_heatL[i - 2]) / 3);
      s_heatL[1] = (uint8_t)(((uint16_t)s_heatL[0] * 3 + s_heatL[1]) >> 2);
      if (random8() < sparking)
        s_heatL[random8(3)] = qadd8(s_heatL[random8(3)], random8(baseBoost, 255));

      // Bras droit (53 LEDs)
      for (int i = 0; i < LEN_RIGHT; i++)
        s_heatR[i] = qsub8(s_heatR[i], random8(0, (uint8_t)(((cooling * 10) / LEN_RIGHT) + 2)));
      for (int i = LEN_RIGHT - 1; i >= 2; i--)
        s_heatR[i] = (uint8_t)(((uint16_t)s_heatR[i - 1] * 2 + s_heatR[i - 2]) / 3);
      s_heatR[1] = (uint8_t)(((uint16_t)s_heatR[0] * 3 + s_heatR[1]) >> 2);
      if (random8() < sparking)
        s_heatR[random8(4)] = qadd8(s_heatR[random8(4)], random8(baseBoost, 255));
    }

    if (beatBoost)
    {
      s_heatL[0] = qadd8(s_heatL[0], 110);
      s_heatL[1] = qadd8(s_heatL[1], 80);
      s_heatR[0] = qadd8(s_heatR[0], 110);
      s_heatR[1] = qadd8(s_heatR[1], 80);
    }
  }

  for (int i = 0; i < LEN_LEFT; i++)
    blendLeft(i, applyGamma(ColorFromPalette(kFirePalette, scale8(s_heatL[i], 235), 255, LINEARBLEND)), 105);
  for (int i = 0; i < LEN_RIGHT; i++)
    blendRight(i, applyGamma(ColorFromPalette(kFirePalette, scale8(s_heatR[i], 235), 255, LINEARBLEND)), 105);
}

// Mode 6 : Flamme audio
static void modeSoundFire(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  stepFire1D((uint8_t)map(env, 0, 255, 88, 28),
             (uint8_t)map(env, 0, 255, 45, 225),
             (uint8_t)map(env, 0, 255, 90, 215),
             s_beatTriggered);
  showLeds();
}

// Mode 7 : Cascade audio liquide partant du pilier vers gauche et droite
static void modeSoundWaterfall(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  s_wfScroll16 += (uint16_t)(((uint32_t)dtMs * 16) / 30);

  while (s_wfScroll16 >= 16)
  {
    s_wfScroll16 -= 16;
    for (int i = LEN_LEFT - 1; i >= 1; i--)
    {
      s_wfL[i] = s_wfL[i - 1];
      s_wfL[i].nscale8(246);
    }
    for (int i = LEN_RIGHT - 1; i >= 1; i--)
    {
      s_wfR[i] = s_wfR[i - 1];
      s_wfR[i].nscale8(249);
    }

    const uint8_t hue = (uint8_t)(172 - scale8(env, 172));
    CRGB c = (env > 10) ? applyGamma(CHSV(hue, 230, env)) : CRGB(1, 2, 6);
    if (s_beatTriggered)
      c = CRGB(255, 225, 175);
    s_wfL[0] = c;
    s_wfR[0] = c;
  }

  const fract8 frac = (fract8)(s_wfScroll16 << 4);
  setLeft(0, s_wfL[0]);
  for (int i = 1; i < LEN_LEFT; i++)
    setLeft(i, blend(s_wfL[i], s_wfL[i - 1], frac));
  setRight(0, s_wfR[0]);
  for (int i = 1; i < LEN_RIGHT; i++)
    setRight(i, blend(s_wfR[i], s_wfR[i - 1], frac));

  showLeds();
}

// Mode 8 : Scanner pendulaire sur toute la ligne (0 <-> 81)
static void modeScanner(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(75, (int)(dtMs * 2)));

  const uint16_t speed = (uint16_t)(14 + (env >> 3));
  s_scanPhase16 += (uint16_t)(((uint32_t)speed * dtMs) / 8);
  const uint8_t s = sin8((uint8_t)(s_scanPhase16 >> 8));
  const int16_t pos16 = (int16_t)(((uint32_t)s * ((NUM_LEDS - 1) * 16)) / 255);

  const uint8_t hue = (uint8_t)(s_timeAccumMs / 45 + (pos16 >> 5));
  const uint8_t val = (uint8_t)max(115, (int)env);
  const CRGB c = applyGamma(CHSV(hue, 225, val));
  CRGB halo = c;
  halo.nscale8(120);
  addWireSubpixel(pos16, c);
  addWireSubpixel(pos16 - 16, halo);
  addWireSubpixel(pos16 + 16, halo);
  showLeds();
}

// Mode 9 : Aurore audio (rubans inoise8 le long des 2 murs)
static void modeAurora(uint16_t dtMs)
{
  static uint32_t t16 = 0;
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  t16 += (uint32_t)dtMs * (uint32_t)(2 + (env >> 4));
  const uint16_t t = (uint16_t)(t16 >> 4);
  const uint8_t bright = (uint8_t)map(env, 0, 255, 70, 255);

  for (int i = 0; i < LEN_LEFT; i++)
  {
    const uint8_t n = inoise8((uint16_t)i * 18 - t, 100);
    setLeft(i, applyGamma(ColorFromPalette(kAuroraPalette, n, bright, LINEARBLEND)));
  }
  for (int i = 0; i < LEN_RIGHT; i++)
  {
    const uint8_t n = inoise8((uint16_t)i * 18 - t, 220);
    setRight(i, applyGamma(ColorFromPalette(kAuroraPalette, n, bright, LINEARBLEND)));
  }
  showLeds();
}

// Mode 10 : Éclairs doux (segments lumineux doux sur les murs à chaque beat)
static void modeBeatFlash(uint16_t dtMs)
{
  const uint8_t env = updateAudioEnvelope(samplePeakToPeak(), dtMs);
  fadeToBlackBy(leds, NUM_LEDS, (uint8_t)min(70, (int)(dtMs * 2)));

  for (int i = 0; i < NUM_LEDS; i++)
  {
    if (leds[i].getAverageLight() < 5)
      leds[i] = CRGB(1, 2, 7);
  }

  if (s_beatTriggered)
  {
    const int center = random8(4, NUM_LEDS - 4);
    const uint8_t hue = random8();
    for (int k = -3; k <= 3; k++)
    {
      const uint8_t v = (uint8_t)(255 - abs(k) * 55);
      leds[center + k] += applyGamma(CHSV(hue, 190, v));
    }
  }
  else if (env > 55 && random8() < 45)
  {
    leds[random8(NUM_LEDS)] += applyGamma(CHSV((uint8_t)(s_timeAccumMs / 35), 200, scale8(env, 150)));
  }
  showLeds();
}

void runSoundMode()
{
  const uint16_t dtMs = stepDeltaMs();
  switch (activeMode % NB_MODE)
  {
  case 0: modeVuClassic(dtMs); break;
  case 1: modeVuSymmetric(dtMs); break;
  case 2: modeVuRelief(dtMs); break;
  case 3: modeSoundRipples(false, dtMs); break;
  case 4: modeSoundRipples(true, dtMs); break;
  case 5: modePulse(dtMs); break;
  case 6: modeSoundFire(dtMs); break;
  case 7: modeSoundWaterfall(dtMs); break;
  case 8: modeScanner(dtMs); break;
  case 9: modeAurora(dtMs); break;
  default: modeBeatFlash(dtMs); break;
  }
}

// ############################################################################################################
//                                    8 MODES DÉCO (SYMBIOSE 29 | 53)
// ############################################################################################################

// Déco 0 : Lueur de chevet (chaud contre le pilier -> ambre très doux vers les extrémités)
static void ambBedsideGlow()
{
  const uint8_t breathe = beatsin8(3, 170, 255);
  for (int i = 0; i < LEN_LEFT; i++)
  {
    const uint8_t pct = (uint8_t)((i * 255) / (LEN_LEFT - 1));
    const uint8_t hue = (uint8_t)map(pct, 0, 255, 28, 16);
    const uint8_t sat = (uint8_t)map(pct, 0, 255, 165, 235);
    const uint8_t val = scale8((uint8_t)map(pct, 0, 255, 245, 110), breathe);
    setLeft(i, applyGamma(CHSV(hue, sat, val)));
  }
  for (int i = 0; i < LEN_RIGHT; i++)
  {
    const uint8_t pct = (uint8_t)((i * 255) / (LEN_RIGHT - 1));
    const uint8_t hue = (uint8_t)map(pct, 0, 255, 28, 16);
    const uint8_t sat = (uint8_t)map(pct, 0, 255, 165, 235);
    const uint8_t val = scale8((uint8_t)map(pct, 0, 255, 245, 110), breathe);
    setRight(i, applyGamma(CHSV(hue, sat, val)));
  }
  showLeds();
}

// Déco 1 : Cheminée (feu 1D doux rayonnant depuis le pilier vers les 2 murs)
static void ambFireplace()
{
  stepFire1D(46, 125, 160, false);
  showLeds();
}

// Déco 2 : Aurore boréale (rubans lents depuis le pilier)
static void ambAuroraBorealis()
{
  const uint16_t t = (uint16_t)(s_timeAccumMs / 16);
  for (int i = 0; i < LEN_LEFT; i++)
  {
    const uint8_t n = inoise8((uint16_t)i * 15 - t, 60);
    const uint8_t v = (uint8_t)map(sin8((uint8_t)(i * 8 - (t >> 2))), 0, 255, 125, 245);
    setLeft(i, applyGamma(ColorFromPalette(kAuroraPalette, n, v, LINEARBLEND)));
  }
  for (int i = 0; i < LEN_RIGHT; i++)
  {
    const uint8_t n = inoise8((uint16_t)i * 15 - t, 180);
    const uint8_t v = (uint8_t)map(sin8((uint8_t)(i * 8 - (t >> 2) + 40)), 0, 255, 125, 245);
    setRight(i, applyGamma(ColorFromPalette(kAuroraPalette, n, v, LINEARBLEND)));
  }
  showLeds();
}

// Déco 3 : Océan calme (houle continue sur toute la longueur des 82 LEDs)
static void ambOceanWave()
{
  const uint8_t phase = (uint8_t)(s_timeAccumMs / 24);
  for (int i = 0; i < NUM_LEDS; i++)
  {
    const uint8_t w1 = sin8((uint8_t)(i * 7 - phase));
    const uint8_t w2 = sin8((uint8_t)(i * 4 + (phase >> 1)));
    const uint8_t wave = (uint8_t)(((uint16_t)w1 + w2) >> 1);
    const uint8_t hue = (uint8_t)map(wave, 0, 255, 162, 124);
    const uint8_t sat = (uint8_t)map(wave, 0, 255, 245, 165);
    const uint8_t val = (uint8_t)map(wave, 0, 255, 60, 240);
    leds[i] = applyGamma(CHSV(hue, sat, val));
  }
  showLeds();
}

// Déco 4 : Coucher de soleil (ambre au centre -> corail -> indigo aux extrémités)
static void ambSunset()
{
  const uint8_t drift = beatsin8(2, 0, 34);
  const uint8_t breathe = beatsin8(3, 190, 255);
  for (int i = 0; i < LEN_LEFT; i++)
  {
    const uint8_t idx = (uint8_t)(map(i, 0, LEN_LEFT - 1, 0, 128) + drift);
    setLeft(i, applyGamma(ColorFromPalette(kSunsetPalette, idx, breathe, LINEARBLEND)));
  }
  for (int i = 0; i < LEN_RIGHT; i++)
  {
    const uint8_t idx = (uint8_t)(map(i, 0, LEN_RIGHT - 1, 0, 128) + drift);
    setRight(i, applyGamma(ColorFromPalette(kSunsetPalette, idx, breathe, LINEARBLEND)));
  }
  showLeds();
}

// Déco 5 : Lucioles flottantes sub-pixel sur les 82 LEDs
static void ambFireflies(uint16_t dtMs)
{
  if (!s_fliesInit)
  {
    s_fliesInit = true;
    for (uint8_t i = 0; i < 10; i++)
    {
      s_flies[i].pos16 = (uint16_t)random8(2, NUM_LEDS - 2) * 16;
      s_flies[i].vx = (random8(2) == 0) ? 1 : -1;
      s_flies[i].phase16 = (uint16_t)random16();
      s_flies[i].speed16 = (uint16_t)random8(8, 17);
      s_flies[i].hue = random8(24, 44);
    }
  }

  for (int i = 0; i < NUM_LEDS; i++)
    leds[i] = applyGamma(CHSV(164, 225, 18));

  for (uint8_t i = 0; i < 10; i++)
  {
    const uint16_t prev = s_flies[i].phase16;
    s_flies[i].phase16 += (uint16_t)(s_flies[i].speed16 * dtMs);
    int32_t nextPos = (int32_t)s_flies[i].pos16 + ((int32_t)s_flies[i].vx * (int32_t)dtMs) / 45;
    if (nextPos >= 16 && nextPos <= (int32_t)((NUM_LEDS - 2) * 16))
      s_flies[i].pos16 = (uint16_t)nextPos;

    if (s_flies[i].phase16 < prev)
    {
      s_flies[i].pos16 = (uint16_t)random8(2, NUM_LEDS - 2) * 16;
      s_flies[i].vx = (random8(2) == 0) ? 1 : -1;
      s_flies[i].speed16 = (uint16_t)random8(8, 17);
      s_flies[i].hue = random8(24, 44);
    }

    const uint8_t glow = gamma8(sin8((uint8_t)(s_flies[i].phase16 >> 9)));
    addWireSubpixel((int16_t)s_flies[i].pos16, CHSV(s_flies[i].hue, 180, glow));
  }
  showLeds();
}

// Déco 6 : Lampe à lave (4 bulles chaudes qui dérivent lentement sur les 82 LEDs)
static void ambLavaLamp()
{
  const int16_t b0 = beatsin8(2, 4, NUM_LEDS - 5);
  const int16_t b1 = beatsin8(3, 4, NUM_LEDS - 5, 0, 64);
  const int16_t b2 = beatsin8(2, 4, NUM_LEDS - 5, 0, 128);
  const int16_t b3 = beatsin8(4, 4, NUM_LEDS - 5, 0, 192);

  for (int i = 0; i < NUM_LEDS; i++)
  {
    const int d0 = abs(i - b0);
    const int d1 = abs(i - b1);
    const int d2 = abs(i - b2);
    const int d3 = abs(i - b3);
    const uint8_t e0 = (d0 < 14) ? (uint8_t)((14 - d0) * 16) : 0;
    const uint8_t e1 = (d1 < 12) ? (uint8_t)((12 - d1) * 17) : 0;
    const uint8_t e2 = (d2 < 16) ? (uint8_t)((16 - d2) * 14) : 0;
    const uint8_t e3 = (d3 < 10) ? (uint8_t)((10 - d3) * 18) : 0;
    const uint8_t energy = qadd8(qadd8(e0, e1), qadd8(e2, e3));
    leds[i] = applyGamma(ColorFromPalette(kLavaPalette, energy, 240, LINEARBLEND));
  }
  showLeds();
}

// Déco 7 : Spectre lent (s'écoule doucement depuis le pilier vers les 2 murs)
static void ambSpectrum()
{
  const uint8_t baseHue = (uint8_t)(s_timeAccumMs / 50);
  for (int i = 0; i < LEN_LEFT; i++)
    setLeft(i, applyGamma(CHSV((uint8_t)(baseHue + i * 3), 195, 230)));
  for (int i = 0; i < LEN_RIGHT; i++)
    setRight(i, applyGamma(CHSV((uint8_t)(baseHue + i * 3), 195, 230)));
  showLeds();
}

void runAmbientMode()
{
  static unsigned long lastFrame = 0;
  const unsigned long now = millis();
  if (now - lastFrame < 16)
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
  default: ambSpectrum(); break;
  }
}
