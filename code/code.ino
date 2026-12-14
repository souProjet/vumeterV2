#include <FastLED.h>
#include "led_layout.h"
#include "platform_compat.h"
#include "esp32_tasks.h"
#include "button_input.h"
#include "app_state.h"
#include "web_control.h"
#include "modes_extended.h"
#include "power_utils.h"
#include "layout_map.h"
#include "sync_udp.h"

extern volatile bool g_syncStateChanged;

const int buttonPin1 = VUMETER_BTN1;
const int buttonPin2 = VUMETER_BTN2;

// Bouton NO vers GND + INPUT_PULLUP : appuyé = LOW
#define BTN_PRESSED LOW
#define BTN_DEBOUNCE_MS 35

// ESP8266 : debounce dans loop(). Sur ESP32 voir button_input.cpp (tâche dédiée).
#if !defined(ARDUINO_ARCH_ESP32)
bool debouncedClick(int pin, int &lastReading, int &stableState, unsigned long &debounceMs,
                    bool &armed)
{
  const int reading = digitalRead(pin);
  if (reading != lastReading)
    debounceMs = millis();
  lastReading = reading;

  if ((millis() - debounceMs) < BTN_DEBOUNCE_MS)
    return false;

  if (reading == stableState)
    return false;

  stableState = reading;
  if (stableState == BTN_PRESSED)
  {
    if (!armed)
      return false;
    armed = false;
    return true;
  }
  armed = true;
  return false;
}
#endif

// Variables exposées à web_control.cpp (/api/status)
unsigned int sampleavg = 0;
int peakspersec = 0;

byte lastActiveMode = 255;
byte lastAmbientMode = 255;
bool lastSoundProfile = true;
unsigned long lastAutoCycleMs = 0;
bool lastAutoCycleEnabled = false;

#if !defined(ARDUINO_ARCH_ESP32)
int profileBtnLastReading = HIGH;
int profileBtnStable = HIGH;
unsigned long profileBtnDebounceMs = 0;
bool profileBtnArmed = true;

int modeBtnLastReading = HIGH;
int modeBtnStable = HIGH;
unsigned long modeBtnDebounceMs = 0;
bool modeBtnArmed = true;
#endif

#if FASTLED_VERSION < 3001000
#error "Requires FastLED 3.1 or later; check github for latest code."
#endif

CRGB leds[NUM_LEDS];
CRGB leds2815[NUM_LEDS_2815];

// ############################################################################################################
//                                              SETUP
// ############################################################################################################
void setup()
{
  Serial.begin(115200);
  Serial.println();
  printResetReason();

  loadPersistedSettings();
  lastSoundProfile = soundProfile;

  platformAdcInit();
  calibrateMicAtBoot();

  pinMode(buttonPin1, INPUT_PULLUP);
  pinMode(buttonPin2, INPUT_PULLUP);
  digitalWrite(buttonPin1, HIGH);
  digitalWrite(buttonPin2, HIGH);

#if !defined(ARDUINO_ARCH_ESP32)
  profileBtnLastReading = profileBtnStable = digitalRead(buttonPin2);
  modeBtnLastReading = modeBtnStable = digitalRead(buttonPin1);
#endif

  pinMode(PIN_WS2812, OUTPUT);
  digitalWrite(PIN_WS2812, LOW);
#if ENABLE_WS2815
  pinMode(PIN_WS2815, OUTPUT);
  digitalWrite(PIN_WS2815, LOW);
#endif

  FastLED.addLeds<WS2812, PIN_WS2812, GRB>(leds, NUM_LEDS);
#if ENABLE_WS2815
  FastLED.addLeds<WS2815, PIN_WS2815, GRB>(leds2815, NUM_LEDS_2815);
#endif
  FastLED.setMaxPowerInVoltsAndMilliamps(PSU_VOLTS, PSU_MILLIAMPS);
  FastLED.setBrightness(ledBrightness);
  FastLED.setDither(0);
  FastLED.clear(true);

  setupWebServer();
  startWebTaskOnCore0();
#if defined(ARDUINO_ARCH_ESP32)
  startButtonPollTaskOnCore0();
#endif
  Serial.println(F("Configure wifi_config.h puis redemarre si besoin."));
}

// ############################################################################################################
//                                              BOUCLE PRINCIPALE
// ############################################################################################################
void loop()
{
#if !defined(ARDUINO_ARCH_ESP32)
  loopWebServer();
#endif
  if (otaInProgress)
    return;

#if defined(ARDUINO_ARCH_ESP32)
  if (g_buttonModeAdvancePending)
  {
    g_buttonModeAdvancePending = false;
    if (soundProfile)
    {
      activeMode++;
      if (activeMode >= NB_MODE)
        activeMode = 0;
    }
    else
    {
      ambientMode++;
      if (ambientMode >= NB_AMBIENT)
        ambientMode = 0;
    }
  }

  if (g_buttonProfileTogglePending)
  {
    g_buttonProfileTogglePending = false;
    soundProfile = !soundProfile;
    resetAnimationState();
    savePersistedSettings();
  }
#else
  if (debouncedClick(buttonPin1, modeBtnLastReading, modeBtnStable, modeBtnDebounceMs,
                     modeBtnArmed))
  {
    if (demoMode)
    {
      demoAdvance(1);
    }
    else if (soundProfile)
    {
      activeMode++;
      if (activeMode >= NB_MODE)
        activeMode = 0;
    }
    else
    {
      ambientMode++;
      if (ambientMode >= NB_AMBIENT)
        ambientMode = 0;
    }
    broadcastSyncState();
  }

  if (debouncedClick(buttonPin2, profileBtnLastReading, profileBtnStable,
                     profileBtnDebounceMs, profileBtnArmed))
  {
    if (!demoMode && !soundProfile)
      soundProfile = true;
    else if (!demoMode && soundProfile)
    {
      demoMode = true;
      demoJumpTo(0);
    }
    else
    {
      demoMode = false;
      soundProfile = false;
    }
    resetAnimationState();
    savePersistedSettings();
    broadcastSyncState();
  }
#endif

  if (g_syncStateChanged)
  {
    g_syncStateChanged = false;
    lastSoundProfile = soundProfile;
    lastActiveMode = activeMode;
    lastAmbientMode = ambientMode;
    lastAutoCycleEnabled = autoCycle;
    lastAutoCycleMs = millis();
    resetAnimationState();
  }

  if (autoCycle != lastAutoCycleEnabled)
  {
    lastAutoCycleEnabled = autoCycle;
    lastAutoCycleMs = millis();
  }

  if (soundProfile != lastSoundProfile)
  {
    lastSoundProfile = soundProfile;
    lastAutoCycleMs = millis();
    resetAnimationState();
  }

  if (activeMode != lastActiveMode)
  {
    lastActiveMode = activeMode;
    lastAutoCycleMs = millis();
    resetAnimationState();
    savePersistedSettings();
  }

  if (ambientMode != lastAmbientMode)
  {
    lastAmbientMode = ambientMode;
    lastAutoCycleMs = millis();
    resetAnimationState();
    savePersistedSettings();
  }

  if (autoCycle && (millis() - lastAutoCycleMs) >= (unsigned long)autoCycleSec * 1000UL)
  {
    lastAutoCycleMs = millis();
    if (soundProfile)
    {
      activeMode = (uint8_t)((activeMode + 1) % NB_MODE);
      lastActiveMode = activeMode; // Pas d'écriture EEPROM à chaque cycle auto
    }
    else
    {
      ambientMode = (uint8_t)((ambientMode + 1) % NB_AMBIENT);
      lastAmbientMode = ambientMode;
    }
    resetAnimationState();
  }

  if (demoMode)
  {
    runDemoMode();
    return;
  }

  if (!soundProfile)
  {
    runAmbientMode();
    return;
  }

  runSoundMode();
}
