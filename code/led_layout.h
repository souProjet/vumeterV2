#pragma once

#if defined(ARDUINO_ARCH_ESP32)

// --- ESP32 : adapte les GPIO à ta carte (DevKit classique ci-dessous) ---
#ifndef PIN_WS2812
#define PIN_WS2812 5 // Pilier WS2812 — data
#endif
#ifndef PIN_WS2815
#define PIN_WS2815 17 // Bandeaux WS2815 — data
#endif
#ifndef MIC_PIN
#define MIC_PIN 34 // Entrée ADC1 (0–3,3 V)
#endif
#ifndef VUMETER_BTN1
#define VUMETER_BTN1 13
#endif
#ifndef VUMETER_BTN2
// Évite GPIO 2 (LED/boot). Bouton 2 : NO → GND, l’autre patte sur ce GPIO.
#define VUMETER_BTN2 27
#endif

#ifndef ENABLE_WS2815
#define ENABLE_WS2815 1
#endif

#else

// --- NodeMCU / ESP8266 ---
#ifndef ENABLE_WS2815
#define ENABLE_WS2815 0
#endif
#define PIN_WS2812 15 // D8 — pilier central 4×17
#define PIN_WS2815 4  // D2 — données WS2815
#define MIC_PIN A0
#define VUMETER_BTN1 13 // D7
#define VUMETER_BTN2 2  // D4
#endif

// Centre : 4×17 WS2812, zigzag (4 bandes), fil bas-gauche
#define NUM_ROWS 4
#define NUM_COLS 17
#define NUM_LEDS (NUM_ROWS * NUM_COLS)
#define NUM_LEDS_HALF (NUM_LEDS / 2)

// Bandeaux : 82 LED logiques sur le fil (29 vers la gauche + 53 vers la droite depuis le centre)
#define LEN_SEG_29 29
#define LEN_SEG_53 53
#define OFF_LINE 0
#define LEN_LINE (LEN_SEG_29 + LEN_SEG_53)

#define OFF_SEG_29 OFF_LINE
#define OFF_SEG_53 (OFF_SEG_29 + LEN_SEG_29)

#define NUM_LEDS_2815 LEN_LINE
