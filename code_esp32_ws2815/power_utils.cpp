#include "power_utils.h"
#include "app_state.h"
#include <FastLED.h>
#include <Preferences.h>

#define SETTINGS_MAGIC 0x4C494E31u

static Preferences nvPrefs;

void showLeds()
{
  yield();
  static unsigned long lastShowMs = 0;
  const unsigned long elapsed = millis() - lastShowMs;
  if (elapsed < 16) // ~60 FPS propres sur ESP32 RMT5
    delay(16 - elapsed);
  lastShowMs = millis();
  FastLED.show();
}

void loadPersistedSettings()
{
  nvPrefs.begin("vumline", true);
  if (!nvPrefs.isKey("magic") || nvPrefs.getUInt("magic", 0) != SETTINGS_MAGIC)
  {
    nvPrefs.end();
    return;
  }
  uint8_t m = nvPrefs.getUChar("mode", 0);
  uint8_t b = nvPrefs.getUChar("bright", 110);
  uint8_t prof = nvPrefs.getUChar("prof", 1);
  uint8_t amb = nvPrefs.getUChar("amb", 0);
  uint16_t sens = nvPrefs.getUShort("sens", 750);
  uint8_t bt = nvPrefs.getUChar("beat", 30);
  uint8_t ac = nvPrefs.getUChar("autoC", 0);
  uint16_t as = nvPrefs.getUShort("autoS", 60);
  uint8_t sy = nvPrefs.getUChar("sync", 1);
  nvPrefs.end();

  if (m < NB_MODE)
    activeMode = m;
  if (b >= 10 && b <= 200)
    ledBrightness = b;
  soundProfile = (prof == 2);
  if (amb < NB_AMBIENT)
    ambientMode = amb;
  if (sens >= 80 && sens <= 1023)
    inputCeiling = sens;
  if (bt >= 5 && bt <= 80)
    beatThreshold = bt;
  autoCycle = (ac == 1);
  if (as >= 15 && as <= 900)
    autoCycleSec = as;
  syncEnabled = (sy != 0);
}

void savePersistedSettings()
{
  nvPrefs.begin("vumline", false);
  nvPrefs.putUInt("magic", SETTINGS_MAGIC);
  nvPrefs.putUChar("mode", activeMode);
  nvPrefs.putUChar("bright", ledBrightness);
  nvPrefs.putUChar("prof", soundProfile ? 2 : 1);
  nvPrefs.putUChar("amb", ambientMode);
  nvPrefs.putUShort("sens", inputCeiling);
  nvPrefs.putUChar("beat", beatThreshold);
  nvPrefs.putUChar("autoC", autoCycle ? 1 : 0);
  nvPrefs.putUShort("autoS", autoCycleSec);
  nvPrefs.putUChar("sync", syncEnabled ? 1 : 0);
  nvPrefs.end();
}
