#include "arduinoFFT.h"
#include <FastLED.h>

#define SAMPLES 1024         // power of 2
#define SAMPLING_FREQ 24000  // 12 kHz Fmax = sampleF /2
#define AMPLITUDE 100        // sensitivity
#define FREQUENCY_BANDS 4    // Change to 4

#define ANALOG_PIN A0

double vImag[SAMPLES];
double vReal[SAMPLES];
unsigned long sampling_period_us;
arduinoFFT fft = arduinoFFT(vReal, vImag, SAMPLES, SAMPLING_FREQ);

float reference = log10(50.0);

double coutoffFrequencies[FREQUENCY_BANDS];

#define NUM_LEDS 68
#define NUM_BANDS 4
#define LED_PIN 15

CRGB leds[NUM_LEDS];

void setup() {
  Serial.begin(115200);

  FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS);

  sampling_period_us = (1.0 / SAMPLING_FREQ) * pow(10.0, 6);

  double basePot = pow(SAMPLING_FREQ / 2.0, 1.0 / FREQUENCY_BANDS);
  coutoffFrequencies[0] = basePot;
  for (int i = 1; i < FREQUENCY_BANDS; i++) {
    coutoffFrequencies[i] = basePot * coutoffFrequencies[i - 1];
  }
}

void loop() {
  for (int i = 0; i < SAMPLES; i++) {
    unsigned long newTime = micros();
    int value = analogRead(ANALOG_PIN);
    vReal[i] = value;
    vImag[i] = 0;
    while (micros() < (newTime + sampling_period_us)) {
      yield();
    }
  }

  fft.DCRemoval();
  fft.Windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
  fft.Compute(FFT_FORWARD);
  fft.ComplexToMagnitude();

  double median[20];
  double max[20];
  int index = 0;
  double hzPerSample = (1.0 * SAMPLING_FREQ) / SAMPLES;
  double hz = 0;
  double maxinband = 0;
  double sum = 0;
  int count = 0;
  for (int i = 2; i < (SAMPLES / 2); i++) {
    count++;
    sum += vReal[i];
    if (vReal[i] > max[index]) {
      max[index] = vReal[i];
    }
    if (hz > coutoffFrequencies[index]) {
      median[index] = sum / count;
      sum = 0.0;
      count = 0;
      index++;
      max[index] = 0;
      median[index] = 0;
    }
    hz += hzPerSample;
  }

  if (sum > 0.0) {
    median[index] = sum / count;
    if (median[index] > maxinband) {
      maxinband = median[index];
    }
  }
    for (int band = 0; band < NUM_BANDS; band++) {
    int startIndex, endIndex, step;
    
    if (band % 2 == 0) {
      // Si la bande est paire, allumez dans l'ordre normal
      startIndex = band * (NUM_LEDS / NUM_BANDS);
      endIndex = (band + 1) * (NUM_LEDS / NUM_BANDS) - 1;
      step = 1;
    } else {
      // Si la bande est impaire, allumez dans l'ordre inverse
      startIndex = (band + 1) * (NUM_LEDS / NUM_BANDS) - 1;
      endIndex = band * (NUM_LEDS / NUM_BANDS);
      step = -1;
    }

    int mappedValue = map(median[band], 0, max[band], 0, 16);

    // Allumez les LEDs de la bande actuelle jusqu'à la valeur mappée
    for (int i = startIndex; i != endIndex - step; i += step) {
      leds[i] = CRGB(50, 50, 50); // Couleur rouge, ajustez selon vos besoins
      if (i == endIndex) break;
    }

    // Éteignez les LEDs au-delà de la valeur mappée
    for (int i = startIndex + step * (mappedValue + 1); i != endIndex; i += step) {
      leds[i] = CRGB(0, 0, 0); // Éteindre les LEDs
    }
  }

  // Affichez les changements sur le bandeau LED
  FastLED.show();

  // Ajoutez un délai si nécessaire
  // delay(2);
}
