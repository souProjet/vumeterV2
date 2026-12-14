#include <FastLED.h>

#define DATA_PIN 15
#define NUM_ROWS 4
#define NUM_COLS 17
#define NUM_LEDS (NUM_ROWS * NUM_COLS)

CRGB leds[NUM_LEDS];

void setup()
{
    FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
}

// Fonction pour l'animation "en attente de connexion wifi"
void waitForWifiAnim()
{
    // Définir la couleur de départ de la vague en HSV
    CHSV waveColorHSV(160, 255, 255);  // Teinte (H), Saturation (S), Valeur (V)

    // Effet de rotation des couleurs (hue-rotate)
    const int hueIncrement = 5;  // Ajustez la vitesse de rotation

    // Effacer toutes les LEDS
    fill_solid(leds, NUM_LEDS, CRGB::Black);

    // Animation de la vague avec dégradé de couleur
    for (int col = 0; col < NUM_COLS; col++)
    {
        for (int row = NUM_ROWS - 1; row >= 0; row--)
        {
            int index;

            // Si la colonne est paire, inverser les lignes
            if (col % 2 == 0)
            {
                index = col * NUM_ROWS + row;
            }
            else
            {
                index = col * NUM_ROWS + (NUM_ROWS - 1 - row);
            }

            // Allumer la LED à l'index avec la couleur de la vague
            leds[index] = waveColorHSV;

            // Augmenter la teinte pour l'effet de rotation des couleurs
            waveColorHSV.hue += hueIncrement;

            // Convertir la couleur de HSV en RGB
            CRGB waveColorRGB = waveColorHSV;

            // Afficher les changements sur les LEDS
            FastLED.show();

            // Attendre un court instant pour créer l'effet de vague
            delay(30);

            // Éteindre la LED à l'index
            leds[index] = CRGB::Black;
        }
    }
}

void loop()
{
    // Appeler la fonction de l'animation wifi
    waitForWifiAnim();
}
