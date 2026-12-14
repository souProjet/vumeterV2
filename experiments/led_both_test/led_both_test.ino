#include <FastLED.h>

// WS2812 : D8. WS2815 : D2 (GPIO 4), BI du premier pixel à la masse.
#define PIN_2812 15
#define PIN_2815 4
#define NUM_2812 (4 * 17)
#define NUM_2815 19

#define MIC_PIN A0
const int buttonPin1 = 13; // D7
const int buttonPin2 = 2;  // D4

CRGB leds2812[NUM_2812];
CRGB leds2815[NUM_2815];

void showBoth(const CRGB &color2812, const CRGB &color2815)
{
  fill_solid(leds2812, NUM_2812, color2812);
  fill_solid(leds2815, NUM_2815, color2815);
  FastLED.show();
}

void setup()
{
  Serial.begin(115200);
  pinMode(buttonPin1, INPUT_PULLUP);
  pinMode(buttonPin2, INPUT_PULLUP);

  FastLED.addLeds<WS2812, PIN_2812, GRB>(leds2812, NUM_2812);
  FastLED.addLeds<WS2815, PIN_2815, GRB>(leds2815, NUM_2815);
  FastLED.setBrightness(48);
  FastLED.clear(true);

  Serial.println();
  Serial.println("TEST deux rubans");
  Serial.println("WS2812 D8 / 68 LED, WS2815 D2 / 19 LED");
}

void loop()
{
  int mic = analogRead(MIC_PIN);
  int b1 = digitalRead(buttonPin1);
  int b2 = digitalRead(buttonPin2);
  Serial.printf("mic=%d bouton1=%s bouton2=%s\n",
                mic,
                b1 == LOW ? "APPUYE" : "relache",
                b2 == LOW ? "APPUYE" : "relache");

  Serial.println("WS2812 rouge, WS2815 eteint");
  showBoth(CRGB::Red, CRGB::Black);
  delay(600);

  Serial.println("WS2812 eteint, WS2815 rouge");
  showBoth(CRGB::Black, CRGB::Red);
  delay(600);

  Serial.println("les deux verts");
  showBoth(CRGB::Green, CRGB::Green);
  delay(600);

  Serial.println("les deux bleus");
  showBoth(CRGB::Blue, CRGB::Blue);
  delay(600);

  Serial.println("chenille");
  for (int i = 0; i < NUM_2812; i++)
  {
    fill_solid(leds2812, NUM_2812, CRGB::Black);
    fill_solid(leds2815, NUM_2815, CRGB::Black);
    leds2812[i] = CRGB::White;
    leds2815[i % NUM_2815] = CRGB::White;
    FastLED.show();
    delay(30);
  }
}
