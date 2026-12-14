#pragma once

#include <Arduino.h>

#define PSU_VOLTS 5
#define PSU_MILLIAMPS 1200

void showLeds();
void loadPersistedSettings();
void savePersistedSettings();
