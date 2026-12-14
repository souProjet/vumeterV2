#include <FastLED.h>
#define N_PIXELS 68  // Number of pixels in strand
#define N_PIXELS_HALF (N_PIXELS / 2)
#define MIC_PIN A0         // Microphone is attached to this analog pin
#define LED_PIN 15           // NeoPixel LED strand is connected to this pin
#define SAMPLE_WINDOW 10     // Sample window for average level
#define PEAK_HANG 24         //Time of pause before peak dot falls
#define PEAK_FALL 8         //Rate of falling peak dot
#define INPUT_FLOOR 10       //Lower range of analogRead input
#define INPUT_CEILING 500    //Max range of analogRead input, the lower the value the more sensitive (1023 = max)300 (150)

CRGB leds[N_PIXELS];

unsigned int sample;

byte peak = 16;  // Peak level of column; used for falling dots
byte dotCount = 0;      //Frame counter for peak dot
byte dotHangCount = 0;  //Frame counter for holding peak dot

void setup() {
  Serial.begin(115200);

  FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, N_PIXELS);
  FastLED.show();  // all pixels to 'off'

  delay(3000);
}


float fscale(float originalMin, float originalMax, float newBegin, float newEnd, float inputValue, float curve) {

  float OriginalRange = 0;
  float NewRange = 0;
  float zeroRefCurVal = 0;
  float normalizedCurVal = 0;
  float rangedValue = 0;
  boolean invFlag = 0;

  // condition curve parameter
  // limit range

  if (curve > 10) curve = 10;
  if (curve < -10) curve = -10;

  curve = (curve * -.1);   // - invert and scale - this seems more intuitive - postive numbers give more weight to high end on output
  curve = pow(10, curve);  // convert linear scale into lograthimic exponent for other pow function


  // Check for out of range inputValues
  if (inputValue < originalMin) {
    inputValue = originalMin;
  }
  if (inputValue > originalMax) {
    inputValue = originalMax;
  }

  // Zero Refference the values
  OriginalRange = originalMax - originalMin;

  if (newEnd > newBegin) {
    NewRange = newEnd - newBegin;
  } else {
    NewRange = newBegin - newEnd;
    invFlag = 1;
  }

  zeroRefCurVal = inputValue - originalMin;
  normalizedCurVal = zeroRefCurVal / OriginalRange;  // normalize to 0 - 1 float


  // Check for originalMin > originalMax  - the math for all other cases i.e. negative numbers seems to work out fine
  if (originalMin > originalMax) {
    return 0;
  }

  if (invFlag == 0) {
    rangedValue = (pow(normalizedCurVal, curve) * NewRange) + newBegin;

  } else  // invert the ranges
  {
    rangedValue = newBegin - (pow(normalizedCurVal, curve) * NewRange);
  }

  return rangedValue;
}


// Input a value 0 to 255 to get a color value.
// The colors are a transition r - g - b - back to r.
CRGB Wheel(byte WheelPos) {
  if (WheelPos < 85) {
    return CRGB(WheelPos * 3, 255 - WheelPos * 3, 0);
  } else if (WheelPos < 170) {
    WheelPos -= 85;
    return CRGB(255 - WheelPos * 3, 0, WheelPos * 3);
  } else {
    WheelPos -= 170;
    return CRGB(0, WheelPos * 3, 255 - WheelPos * 3);
  }
}


//Used to draw a line between two points of a given color
void drawLine(uint8_t from, uint8_t to, CRGB c) {
  uint8_t fromTemp;
  if (from > to) {
    fromTemp = from;
    from = to;
    to = fromTemp;
  }
  for (int i = from; i <= to; i++) {
    leds[i] = c;
  }
}

void loop() {

  //for mic
  uint8_t i;
  uint16_t minLvl, maxLvl;
  int n, height;
  // end mic
  

  unsigned long startMillis = millis();  // Start of sample window
  float peakToPeak = 0;                  // peak-to-peak level

  unsigned int signalMax = 0;
  unsigned int signalMin = 1023;
  unsigned int c, y;

  while (millis() - startMillis < SAMPLE_WINDOW) {
    sample = analogRead(MIC_PIN);
    if (sample < 1024) {
      if (sample > signalMax) {
        signalMax = sample;
      } else if (sample < signalMin) {
        signalMin = sample;
      }
    }
  }
  peakToPeak = signalMax - signalMin;



for (int i = 0; i <= N_PIXELS_HALF - 1; i++) {
    CRGB color = Wheel(map(i, 0, N_PIXELS_HALF - 1, 30, 150));
    leds[N_PIXELS - i - 1] = color;
    leds[i] = color;
  }

  c = fscale(INPUT_FLOOR, INPUT_CEILING, N_PIXELS_HALF, 0, peakToPeak, 2);

  if (c < peak) {
    peak = c;          // Keep dot on top
    dotHangCount = 0;  // make the dot hang before falling
  }
  if (c <= N_PIXELS_HALF) {  // Fill partial column with off pixels
    drawLine(N_PIXELS_HALF, N_PIXELS_HALF - c, CRGB::Black);
    drawLine(N_PIXELS_HALF, N_PIXELS_HALF + c, CRGB::Black);
  }

  y = N_PIXELS_HALF - peak;
  CRGB color1 = Wheel(map(y, 0, N_PIXELS_HALF - 1, 30, 150));
  leds[y - 1] = color1;

  y = N_PIXELS_HALF + peak;
  leds[y] = color1;

  // Afficher les pixels
  FastLED.show();

  // Frame based peak dot animation
  if (dotHangCount > PEAK_HANG) {    //Peak pause length
    if (++dotCount >= PEAK_FALL) {  //Fall rate
      peak++;
      dotCount = 0;
    }
  } else {
    dotHangCount++;
  }
}
