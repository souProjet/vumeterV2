#pragma once

#include <Arduino.h>

#if defined(ARDUINO_ARCH_ESP32)

// Polling continu sur le core 0 (loop principal peut rester bloqué longtemps dans les modes LED).
void startButtonPollTaskOnCore0();

extern volatile bool g_buttonProfileTogglePending;
extern volatile bool g_buttonModeAdvancePending;

#endif
