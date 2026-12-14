#include <ESP8266WiFi.h>       // Librairie pour gérer le WiFi
#include <ESPAsyncWebServer.h> // Librairie pour gérer le serveur web
#include <FastLED.h>           // Librairie pour gérer les rubans de LED
#include <math.h>              // Librairie pour les fonctions mathématiques

#define MIC_PIN A0         // Microphone is attached to this analog pin
const int buttonPin1 = 13; // Pin du bouton du bouton poussoir 1 (D7)
const int buttonPin2 = 2;  // Pin du bouton du bouton poussoir 2 (D4)

int buttonPushCounter = 0; // Compteur du nombre de fois que le bouton 1 a été appuyé
int buttonState1 = 0;      // Variable pour lire l'état du bouton 1
int lastButtonState1 = 0;  // Variable pour stocker l'état précédent du bouton 1

int buttonState2 = 0;     // Variable pour lire l'état du bouton 2
int lastButtonState2 = 0; // Variable pour stocker l'état précédent du bouton 2

#define DATA_PIN 15                    // Pin de données du ruban de LED
#define NUM_ROWS 4                     // Nombre de lignes de LED
#define NUM_COLS 17                    // Nombre de LED par ligne
#define NUM_LEDS (NUM_ROWS * NUM_COLS) // Nombre total de LED
#define NUM_LEDS_HALF (NUM_LEDS / 2)   // Nombre total de LED divisé par 2

#define SAMPLE_WINDOW 10  // Sample window for average level
#define PEAK_HANG 24      // Time of pause before peak dot falls
#define PEAK_FALL 8       // Rate of falling peak dot
#define INPUT_FLOOR 10    // Lower range of analogRead input
#define INPUT_CEILING 500 // Max range of analogRead input, the lower the value the more sensitive (1023 = max)300 (150)

unsigned int sample;

byte peak = 16;        // Peak level of column; used for falling dots
byte dotCount = 0;     // Frame counter for peak dot
byte dotHangCount = 0; // Frame counter for holding peak dot

byte NB_MODE = 1;

#if FASTLED_VERSION < 3001000
#error "Requires FastLED 3.1 or later; check github for latest code."
#endif
#define BRIGHTNESS 255

CRGB leds[NUM_LEDS]; // Déclaration du ruban de LED pour la librairie FastLED

CRGBPalette16 currentPalette(OceanColors_p); // Palette de couleur pour les animations
CRGBPalette16 targetPalette(CloudColors_p);  // Palette de couleur pour les animations

const char *ssid = "🔥 VUMETER 🔥";

AsyncWebServer server(80);           // Déclaration du serveur web sur le port 80
IPAddress local_IP(192, 168, 4, 22); // Adresse IP du point d'accès
IPAddress gateway(192, 168, 4, 9);   // Adresse IP de la passerelle
IPAddress subnet(255, 255, 255, 0);  // Masque de sous-réseau

// Contenu HTML stocké en mémoire flash (PROGMEM)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>🔥 VUMETER 🔥</title>
</head>
<body>
    <h1>🔥 VUMETER 🔥</h1>
</body>
</html>
)rawliteral";

int new_stations = 0;
int current_stations = 0;

// ############################################################################################################
//                                            ROUTER DU SERVEUR WEB
// ############################################################################################################
void rootPage()
{
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send_P(200, "text/html", index_html); });
}

// ############################################################################################################
//                                              SETUP
// ############################################################################################################
void setup()
{
  Serial.begin(115200);

  pinMode(buttonPin1, INPUT_PULLUP); // Déclaration du bouton poussoir 1 en entrée
  pinMode(buttonPin2, INPUT_PULLUP); // Déclaration du bouton poussoir 2 en entrée
  digitalWrite(buttonPin1, HIGH);    // Activation de la résistance de pull-up
  digitalWrite(buttonPin2, HIGH);    // Activation de la résistance de pull-up

  // Déclaration du ruban de LED pour la librairie FastLED
  FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);

  // Démarre le serveur web
  WiFi.softAPConfig(local_IP, gateway, subnet); // Configuring the AP
  WiFi.softAP(ssid);                            // Start access point
  Serial.print("Point d'accès créé avec le SSID: ");
  Serial.println(ssid);
  Serial.print("Adresse IP du point d'accès: ");
  Serial.println(WiFi.softAPIP());
  rootPage();
  server.begin(); // Start server
}

// ############################################################################################################
//                                  DESSINE UN RECTANGLE BLANC DE 4x17
// ############################################################################################################
void drawWhiteRectangle()
{
  for (int row = 0; row < NUM_ROWS; row++)
  {
    for (int col = 0; col < NUM_COLS; col++)
    {
      int index = row * NUM_COLS + col;

      // Condition pour dessiner le rectangle
      if ((col >= 0 && col < 17) && (row == 0 || row == 3 || (col == 0 && (row == 1 || row == 2)) || (col == 16 && (row == 1 || row == 2))))
      {
        leds[index] = CRGB(50, 50, 50);
      }
      else
      {
        leds[index] = CRGB::Black;
      }
    }
  }
}

// ############################################################################################################
//                                  DESSINE UNE LIGNE ROUGE DE 2 PIXELS DE LARGE
// ############################################################################################################
void drawRedLine(int position, CRGB color)
{
  for (int row = 1; row < NUM_ROWS - 1; row++)
  {
    int index;

    // Inversion pour les bandes paires
    if (row % 2 == 0)
    {
      index = row * NUM_COLS + position;
    }
    else
    {
      index = row * NUM_COLS + (NUM_COLS - 1 - position);
    }

    leds[index] = color;
  }
}

// ############################################################################################################
//                                  VÉRIFIE SI UN NOUVEAU CLIENT S'EST CONNECTÉ
// ############################################################################################################
void checkNewStations()
{

  new_stations = WiFi.softAPgetStationNum();

  if (current_stations < new_stations)
  { // Device is Connected
    current_stations = new_stations;
    Serial.print("Nouveau client connecté, nombre de clients : ");
    Serial.println(current_stations);
  }

  if (current_stations > new_stations)
  { // Device is Disconnected
    current_stations = new_stations;
    Serial.print("Client déconnecté, nombre de clients : ");
    Serial.println(current_stations);
    if (current_stations == 0)
    {
    }
  }
}

void startingAnimation()
{
  // Dessine un rectangle blanc de 4x17
  drawWhiteRectangle();

  // Dessine une ligne rouge de 2 pixels de large qui se déplace verticalement au milieu de la matrice
  for (int col = 1; col < 16; col++)
  {
    drawRedLine(col, CHSV(col * 16, 255, 255)); // Balayage coloré en fonction de la position de la balle
    FastLED.show();
    delay(50);
    drawWhiteRectangle(); // Efface la ligne précédente
  }

  for (int col = 15; col > 1; col--)
  {
    drawRedLine(col, CHSV(col * 16, 255, 255)); // Balayage coloré en fonction de la position de la balle
    FastLED.show();
    delay(50);
    drawWhiteRectangle(); // Efface la ligne précédente
  }
}

// ############################################################################################################
//                                              BOUCLE PRINCIPALE
// ############################################################################################################
void loop()
{
  checkNewStations();
  mainVumeter();
}

// ############################################################################################################
//                                           VUMETER FUNCTION
// ############################################################################################################

void mainVumeter()
{
  // pour le micro
  uint8_t i;
  uint16_t minLvl, maxLvl;
  int n, height;

  // Lecture de l'état du bouton 1
  buttonState1 = digitalRead(buttonPin1);
  if (buttonState1 != lastButtonState1)
  {
    if (buttonState1 == HIGH)
    {
      buttonPushCounter++;

      if (buttonPushCounter == NB_MODE)
      {
        buttonPushCounter = 0;
      }
    }
  }

  lastButtonState1 = buttonState1;
  switch (buttonPushCounter)
  {
  case 0:
    buttonPushCounter == 0;
    {
      // MODE 1
      vuMode1();
      break;
    }
  }
}

float fscale(float originalMin, float originalMax, float newBegin, float newEnd, float inputValue, float curve)
{

  float OriginalRange = 0;
  float NewRange = 0;
  float zeroRefCurVal = 0;
  float normalizedCurVal = 0;
  float rangedValue = 0;
  boolean invFlag = 0;

  // condition curve parameter
  // limit range

  if (curve > 10)
    curve = 10;
  if (curve < -10)
    curve = -10;

  curve = (curve * -.1);  // - invert and scale - this seems more intuitive - postive numbers give more weight to high end on output
  curve = pow(10, curve); // convert linear scale into lograthimic exponent for other pow function

  // Check for out of range inputValues
  if (inputValue < originalMin)
  {
    inputValue = originalMin;
  }
  if (inputValue > originalMax)
  {
    inputValue = originalMax;
  }

  // Zero Refference the values
  OriginalRange = originalMax - originalMin;

  if (newEnd > newBegin)
  {
    NewRange = newEnd - newBegin;
  }
  else
  {
    NewRange = newBegin - newEnd;
    invFlag = 1;
  }

  zeroRefCurVal = inputValue - originalMin;
  normalizedCurVal = zeroRefCurVal / OriginalRange; // normalize to 0 - 1 float

  // Check for originalMin > originalMax  - the math for all other cases i.e. negative numbers seems to work out fine
  if (originalMin > originalMax)
  {
    return 0;
  }

  if (invFlag == 0)
  {
    rangedValue = (pow(normalizedCurVal, curve) * NewRange) + newBegin;
  }
  else // invert the ranges
  {
    rangedValue = newBegin - (pow(normalizedCurVal, curve) * NewRange);
  }

  return rangedValue;
}

// ############################################################################################################
//                                 Input a value 0 to 255 to get a color value.
//                                 The colors are a transition r - g - b - back to r.
// ############################################################################################################
CRGB Wheel(byte WheelPos)
{
  if (WheelPos < 85)
  {
    return CRGB(WheelPos * 3, 255 - WheelPos * 3, 0);
  }
  else if (WheelPos < 170)
  {
    WheelPos -= 85;
    return CRGB(255 - WheelPos * 3, 0, WheelPos * 3);
  }
  else
  {
    WheelPos -= 170;
    return CRGB(0, WheelPos * 3, 255 - WheelPos * 3);
  }
}

// ############################################################################################################
//                                    Used to draw a line between two points of a given color
// ############################################################################################################
void drawLine(uint8_t from, uint8_t to, CRGB c)
{
  uint8_t fromTemp;
  if (from > to)
  {
    fromTemp = from;
    from = to;
    to = fromTemp;
  }
  for (int i = from; i <= to; i++)
  {
    leds[i] = c;
  }
}

// ############################################################################################################
//                                           VUMETER MODE 1
// ############################################################################################################

void vuMode1()
{

  unsigned long startMillis = millis(); // Start of sample window
  float peakToPeak = 0;                 // peak-to-peak level

  unsigned int signalMax = 0;
  unsigned int signalMin = 1023;
  unsigned int c, y;

  while (millis() - startMillis < SAMPLE_WINDOW)
  {
    sample = analogRead(MIC_PIN);
    if (sample < 1024)
    {
      if (sample > signalMax)
      {
        signalMax = sample;
      }
      else if (sample < signalMin)
      {
        signalMin = sample;
      }
    }
  }
  peakToPeak = signalMax - signalMin;

  for (int i = 0; i <= NUM_LEDS_HALF - 1; i++)
  {
    CRGB color = Wheel(map(i, 0, NUM_LEDS_HALF - 1, 30, 150));
    leds[NUM_LEDS - i - 1] = color;
    leds[i] = color;
  }

  c = fscale(INPUT_FLOOR, INPUT_CEILING, NUM_LEDS_HALF, 0, peakToPeak, 2);

  if (c < peak)
  {
    peak = c;         // Keep dot on top
    dotHangCount = 0; // make the dot hang before falling
  }
  if (c <= NUM_LEDS_HALF)
  { // Fill partial column with off pixels
    drawLine(NUM_LEDS_HALF, NUM_LEDS_HALF - c, CRGB::Black);
    drawLine(NUM_LEDS_HALF, NUM_LEDS_HALF + c, CRGB::Black);
  }

  y = NUM_LEDS_HALF - peak;
  CRGB color1 = Wheel(map(y, 0, NUM_LEDS_HALF - 1, 30, 150));
  leds[y - 1] = color1;

  y = NUM_LEDS_HALF + peak;
  leds[y] = color1;

  // Afficher les pixels
  FastLED.show();

  // Frame based peak dot animation
  if (dotHangCount > PEAK_HANG)
  { // Peak pause length
    if (++dotCount >= PEAK_FALL)
    { // Fall rate
      peak++;
      dotCount = 0;
    }
  }
  else
  {
    dotHangCount++;
  }
}