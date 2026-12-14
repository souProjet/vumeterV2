#pragma once

#include <Arduino.h>

extern uint8_t activeMode;
extern const uint8_t NB_MODE;
extern uint8_t ledBrightness;
extern uint16_t inputCeiling;
extern uint8_t beatThreshold;
extern int lastMicPeak;
extern unsigned int sampleavg;
extern int peakspersec;
extern volatile bool otaInProgress;
extern bool soundProfile;
extern uint8_t ambientMode;
extern const uint8_t NB_AMBIENT;
extern bool autoCycle;
extern uint16_t autoCycleSec;
extern bool syncEnabled;

const char *modeName(uint8_t mode);
const char *ambientModeName(uint8_t mode);
