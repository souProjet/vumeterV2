#include <FastLED.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "line_layout.h"
#include "app_state.h"
#include "web_control.h"
#include "line_modes.h"
#include "power_utils.h"
#include "sync_udp.h"

extern volatile bool g_syncStateChanged;

CRGB leds[NUM_LEDS];

static volatile bool g_btnModePending = false;
static volatile bool g_btnProfilePending = false;

static uint8_t lastActiveMode = 255;
static uint8_t lastAmbientMode = 255;
static bool lastSoundProfile = false;
static unsigned long lastAutoCycleMs = 0;
static bool lastAutoCycleEnabled = false;

static void webLoopTask(void *)
{
  for (;;)
  {
    loopWebServer();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

static bool debouncedClick(int pin, int &lastReading, int &stableState, unsigned long &dbMs, bool &armed)
{
  const int r = digitalRead(pin);
  if (r != lastReading)
    dbMs = millis();
  lastReading = r;
  if ((millis() - dbMs) < 35)
    return false;
  if (r == stableState)
    return false;
  stableState = r;
  if (stableState == LOW)
  {
    if (!armed)
      return false;
    armed = false;
    return true;
  }
  armed = true;
  return false;
}

static void buttonPollTask(void *)
{
  int l1 = digitalRead(LINE_BTN1), s1 = l1;
  int l2 = digitalRead(LINE_BTN2), s2 = l2;
  unsigned long d1 = 0, d2 = 0;
  bool a1 = true, a2 = true;
  for (;;)
  {
    if (debouncedClick(LINE_BTN1, l1, s1, d1, a1))
      g_btnModePending = true;
    if (debouncedClick(LINE_BTN2, l2, s2, d2, a2))
      g_btnProfilePending = true;
    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

void setup()
{
  setCpuFrequencyMhz(160);
  Serial.begin(115200);
  Serial.println(F("\n--- Ligne LED WS2815 (ESP32) ---"));

  loadPersistedSettings();
  lastSoundProfile = soundProfile;
  lastActiveMode = activeMode;
  lastAmbientMode = ambientMode;
  lastAutoCycleEnabled = autoCycle;
  lastAutoCycleMs = millis();

  analogReadResolution(10);
  analogSetAttenuation(ADC_11db);
  calibrateMicAtBoot();

  pinMode(LINE_BTN1, INPUT_PULLUP);
  pinMode(LINE_BTN2, INPUT_PULLUP);

  pinMode(PIN_WS2815, OUTPUT);
  digitalWrite(PIN_WS2815, LOW);

  FastLED.addLeds<WS2815, PIN_WS2815, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(PSU_VOLTS, PSU_MILLIAMPS);
  FastLED.setBrightness(ledBrightness);
  FastLED.setDither(0);
  FastLED.clear(true);

  setupWebServer();
  xTaskCreatePinnedToCore(webLoopTask, "webnet", 10240, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(buttonPollTask, "buttons", 3072, nullptr, 6, nullptr, 0);
}

void loop()
{
  if (otaInProgress)
  {
    delay(5);
    return;
  }

  if (g_btnModePending)
  {
    g_btnModePending = false;
    if (soundProfile)
      activeMode = (uint8_t)((activeMode + 1) % NB_MODE);
    else
      ambientMode = (uint8_t)((ambientMode + 1) % NB_AMBIENT);
    broadcastSyncState();
  }

  if (g_btnProfilePending)
  {
    g_btnProfilePending = false;
    soundProfile = !soundProfile;
    resetAnimationState();
    savePersistedSettings();
    broadcastSyncState();
  }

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
      lastActiveMode = activeMode;
    }
    else
    {
      ambientMode = (uint8_t)((ambientMode + 1) % NB_AMBIENT);
      lastAmbientMode = ambientMode;
    }
    resetAnimationState();
  }

  if (!soundProfile)
    runAmbientMode();
  else
    runSoundMode();
}
