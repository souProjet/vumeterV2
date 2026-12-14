#pragma once

// --- ESP32 (DevKit) : Bandeaux WS2815 (82 LEDs) + Micro MAX9814 ---
#ifndef PIN_WS2815
#define PIN_WS2815 17 // TX2 — Data In (DI) du ruban WS2815 (BI du 1er pixel -> GND)
#endif
#ifndef MIC_PIN
#define MIC_PIN 34 // Entrée ADC1 (MAX9814 OUT : 0,25–2,25 V, centré 1,25 V)
#endif
#ifndef LINE_BTN1
#define LINE_BTN1 13 // Bouton 1 (Mode) : NO -> GND
#endif
#ifndef LINE_BTN2
#define LINE_BTN2 27 // Bouton 2 (Profil Déco/Son) : NO -> GND
#endif

// Topologie confirmée : 82 LEDs en série sur 1 seul fil
//   [0..28]  : 29 LEDs à gauche du pilier (0 = extrémité gauche, 28 = contre le pilier)
//   [29..81] : 53 LEDs à droite du pilier (29 = contre le pilier, 81 = extrémité droite)
#define LEN_LEFT 29
#define LEN_RIGHT 53
#define NUM_LEDS (LEN_LEFT + LEN_RIGHT) // 82

#define PSU_VOLTS 12
#define PSU_MILLIAMPS 3000
