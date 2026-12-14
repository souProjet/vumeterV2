#pragma once

#include <Arduino.h>

extern uint8_t activeMode;
extern const uint8_t NB_MODE;
extern uint8_t ledBrightness;
extern uint16_t inputCeiling;
extern uint8_t beatThreshold;
extern int lastMicPeak;
extern volatile bool otaInProgress;
extern bool soundProfile; // true = réactif au son, false = utilisation normale
extern uint8_t ambientMode;
extern const uint8_t NB_AMBIENT;
extern bool autoCycle;
extern uint16_t autoCycleSec;
extern bool syncEnabled;
extern bool demoMode;
extern uint8_t demoStep;
extern uint8_t demoSec;
extern const uint8_t NB_DEMO;

const char *modeName(uint8_t mode);
const char *ambientModeName(uint8_t mode);
const char *demoStepName(uint8_t step);
