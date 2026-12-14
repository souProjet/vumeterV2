#include <FastLED.h>

#define DATA_PIN 15
#define NUM_ROWS 4
#define NUM_COLS 17
#define NUM_LEDS (NUM_ROWS * NUM_COLS)

CRGB leds[NUM_LEDS];
void setup() {
  FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
}

void drawWhiteRectangle() {
  for (int row = 0; row < NUM_ROWS; row++) {
    for (int col = 0; col < NUM_COLS; col++) {
      int index = row * NUM_COLS + col;

      // Condition pour dessiner le rectangle
      if ((col >= 0 && col < 17) && (row == 0 || row == 3 || (col == 0 && (row == 1 || row == 2)) || (col == 16 && (row == 1 || row == 2)))) {
        leds[index] = CRGB(50, 50, 50);
      } else {
        leds[index] = CRGB::Black;
      }
    }
  }
}

void drawRedLine(int position, CRGB color) {
  for (int row = 1; row < NUM_ROWS - 1; row++) {
    int index;

    // Inversion pour les bandes paires
    if (row % 2 == 0) {
      index = row * NUM_COLS + position;
    } else {
      index = row * NUM_COLS + (NUM_COLS - 1 - position);
    }

    leds[index] = color;
  }
}

void loop() {
  // Dessine un rectangle blanc de 4x17
  drawWhiteRectangle();

  // Dessine une ligne rouge de 2 pixels de large qui se déplace verticalement au milieu de la matrice
  for (int col = 1; col < 16; col++) {
    drawRedLine(col, CHSV(col * 16, 255, 255));  // Balayage coloré en fonction de la position de la balle
    FastLED.show();
    delay(50);
    drawWhiteRectangle();  // Efface la ligne précédente
  }

  for (int col = 15; col > 1; col--) {
    drawRedLine(col, CHSV(col * 16, 255, 255));  // Balayage coloré en fonction de la position de la balle
    FastLED.show();
    delay(50);
    drawWhiteRectangle();  // Efface la ligne précédente
  }
}
