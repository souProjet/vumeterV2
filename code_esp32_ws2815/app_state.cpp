#include "app_state.h"

uint8_t activeMode = 0;
const uint8_t NB_MODE = 11;
uint8_t ledBrightness = 110;
uint16_t inputCeiling = 750;
uint8_t beatThreshold = 30;
int lastMicPeak = 0;
unsigned int sampleavg = 0;
int peakspersec = 0;
volatile bool otaInProgress = false;
bool soundProfile = false;
uint8_t ambientMode = 0;
const uint8_t NB_AMBIENT = 8;
bool autoCycle = false;
uint16_t autoCycleSec = 60;
bool syncEnabled = true;

// Mêmes noms et mêmes indices que le NodeMCU pilier pour une symbiose 1:1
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
};

const char *modeName(uint8_t mode)
{
  return (mode < NB_MODE) ? MODE_NAMES[mode] : "?";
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
};

const char *ambientModeName(uint8_t mode)
{
  return (mode < NB_AMBIENT) ? AMBIENT_NAMES[mode] : "?";
}
