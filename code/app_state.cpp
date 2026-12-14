#include "app_state.h"

uint8_t activeMode = 0;
const uint8_t NB_MODE = 16;
uint8_t ledBrightness = 96;
uint16_t inputCeiling = 800;
uint8_t beatThreshold = 30;
int lastMicPeak = 0;
volatile bool otaInProgress = false;
bool soundProfile = true;
uint8_t ambientMode = 0;
const uint8_t NB_AMBIENT = 16;
bool autoCycle = false;
uint16_t autoCycleSec = 60;
bool syncEnabled = true;
bool demoMode = false;
uint8_t demoStep = 0;
uint8_t demoSec = 5;
const uint8_t NB_DEMO = 12;

static const char *const MODE_NAMES[] = {
    "VU classique",
    "VU symetrique",
    "VU 4 colonnes",
    "Ondes verticales",
    "Ondes + etincelles",
    "Pulse 2D",
    "Flamme audio",
    "Cascade audio",
    "Scanner",
    "Aurore audio",
    "Eclairs doux",
    "Egaliseur 4 bandes",
    "Spirale audio",
    "Cometes audio",
    "Matrix audio",
    "Artifice audio",
};

const char *modeName(uint8_t mode)
{
  if (mode >= NB_MODE)
    return "?";
  return MODE_NAMES[mode];
}

static const char *const AMBIENT_NAMES[] = {
    "Lueur de chevet",
    "Cheminee",
    "Aurore boreale",
    "Ocean calme",
    "Coucher de soleil",
    "Lucioles",
    "Lampe a lave",
    "Spectre lent",
    "Pluie d'orage",
    "Pluie Matrix",
    "Helice ADN",
    "Nebuleuse",
    "Flamme plasma",
    "Foret enchantee",
    "Respiration Zen",
    "Feux d'artifice",
};

const char *ambientModeName(uint8_t mode)
{
  if (mode >= NB_AMBIENT)
    return "?";
  return AMBIENT_NAMES[mode];
}

// Playlist curatée pour le mode Démo : 9 meilleurs effets Son d'abord + 3 effets Déco phares
static const uint8_t DEMO_IS_SOUND[12] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0};
static const uint8_t DEMO_IDX[12] = {
    0,  // VU classique (Son)
    1,  // VU symétrique (Son)
    11, // Égaliseur 4 bandes (Son)
    4,  // Ondes + étincelles (Son)
    5,  // Pulse 2D (Son)
    6,  // Flamme audio (Son)
    7,  // Cascade audio (Son)
    13, // Comètes audio (Son)
    15, // Artifice audio (Son)
    1,  // Cheminée (Déco)
    10, // Hélice ADN (Déco)
    8,  // Pluie d'orage (Déco)
};

const char *demoStepName(uint8_t step)
{
  if (step >= NB_DEMO)
    return "?";
  return DEMO_IS_SOUND[step] ? modeName(DEMO_IDX[step]) : ambientModeName(DEMO_IDX[step]);
}
