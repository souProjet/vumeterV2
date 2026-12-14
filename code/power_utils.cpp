#include "power_utils.h"
#include "app_state.h"
#include <FastLED.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <Preferences.h>
#else
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#endif

#define SETTINGS_MAGIC 0x56453433u

struct PersistedSettings
{
  uint32_t magic;
  uint8_t mode;
  uint8_t brightness;
  uint8_t profile;      // 1 = deco, 2 = sound
  uint8_t ambientPlus1; // 1..NB_AMBIENT
  uint16_t inputCeiling;
  uint8_t beatThreshold;
  uint8_t autoCycle;
  uint16_t autoCycleSec;
  uint8_t syncEnabled;
  uint8_t pad;
};

#if defined(ARDUINO_ARCH_ESP32)
static Preferences nvPrefs;
#else
static bool eepromReady = false;
static void ensureEeprom()
{
  if (!eepromReady)
  {
    EEPROM.begin(sizeof(PersistedSettings) + 8);
    eepromReady = true;
  }
}
#endif

void showLeds()
{
  yield();
  static unsigned long lastShowMs = 0;
#if defined(ARDUINO_ARCH_ESP32)
  const unsigned long minIntervalMs = 16; // ~60 FPS
#else
  const unsigned long minIntervalMs = 25; // ~40 FPS (laisse du temps au Wi-Fi/WebServer mono-cœur ESP8266)
  ESP.wdtFeed();
#endif
  const unsigned long elapsed = millis() - lastShowMs;
  if (elapsed < minIntervalMs)
    delay(minIntervalMs - elapsed);
  lastShowMs = millis();
  FastLED.show();
}

void loadPersistedSettings()
{
  PersistedSettings saved;
  memset(&saved, 0, sizeof(saved));

#if defined(ARDUINO_ARCH_ESP32)
  nvPrefs.begin("vum", true);
  if (!nvPrefs.isKey("magic"))
  {
    nvPrefs.end();
    return;
  }
  saved.magic = nvPrefs.getUInt("magic", 0);
  saved.mode = (uint8_t)nvPrefs.getUChar("mode", 0);
  saved.brightness = (uint8_t)nvPrefs.getUChar("brightness", 96);
  saved.profile = (uint8_t)nvPrefs.getUChar("pad0", 2);
  saved.ambientPlus1 = (uint8_t)nvPrefs.getUChar("pad1", 1);
  saved.inputCeiling = nvPrefs.getUShort("sens", 650);
  saved.beatThreshold = (uint8_t)nvPrefs.getUChar("beat", 30);
  saved.autoCycle = (uint8_t)nvPrefs.getUChar("autoC", 0);
  saved.autoCycleSec = nvPrefs.getUShort("autoS", 60);
  saved.syncEnabled = (uint8_t)nvPrefs.getUChar("sync", 1);
  nvPrefs.end();
#else
  ensureEeprom();
  EEPROM.get(0, saved);
#endif

  if (saved.magic != SETTINGS_MAGIC)
    return;
  if (saved.mode < NB_MODE)
    activeMode = saved.mode;
  if (saved.brightness >= 10 && saved.brightness <= 200)
    ledBrightness = saved.brightness;
  if (saved.profile == 1)
  {
    demoMode = false;
    soundProfile = false;
  }
  else if (saved.profile == 2)
  {
    demoMode = false;
    soundProfile = true;
  }
  else if (saved.profile == 3)
  {
    demoMode = true;
  }
  if (saved.ambientPlus1 >= 1 && saved.ambientPlus1 <= NB_AMBIENT)
    ambientMode = (uint8_t)(saved.ambientPlus1 - 1);
  if (saved.inputCeiling >= 80 && saved.inputCeiling <= 1023)
    inputCeiling = saved.inputCeiling;
  if (saved.beatThreshold >= 5 && saved.beatThreshold <= 80)
    beatThreshold = saved.beatThreshold;
  autoCycle = (saved.autoCycle == 1);
  if (saved.autoCycleSec >= 15 && saved.autoCycleSec <= 900)
    autoCycleSec = saved.autoCycleSec;
  syncEnabled = (saved.syncEnabled != 0);
}

void savePersistedSettings()
{
  PersistedSettings saved;
  saved.magic = SETTINGS_MAGIC;
  saved.mode = activeMode;
  saved.brightness = ledBrightness;
  saved.profile = demoMode ? 3 : (soundProfile ? 2 : 1);
  saved.ambientPlus1 = (uint8_t)(ambientMode + 1);
  saved.inputCeiling = inputCeiling;
  saved.beatThreshold = beatThreshold;
  saved.autoCycle = autoCycle ? 1 : 0;
  saved.autoCycleSec = autoCycleSec;
  saved.syncEnabled = syncEnabled ? 1 : 0;
  saved.pad = 0;

#if defined(ARDUINO_ARCH_ESP32)
  nvPrefs.begin("vum", false);
  nvPrefs.putUInt("magic", saved.magic);
  nvPrefs.putUChar("mode", saved.mode);
  nvPrefs.putUChar("brightness", saved.brightness);
  nvPrefs.putUChar("pad0", saved.profile);
  nvPrefs.putUChar("pad1", saved.ambientPlus1);
  nvPrefs.putUShort("sens", saved.inputCeiling);
  nvPrefs.putUChar("beat", saved.beatThreshold);
  nvPrefs.putUChar("autoC", saved.autoCycle);
  nvPrefs.putUShort("autoS", saved.autoCycleSec);
  nvPrefs.putUChar("sync", saved.syncEnabled);
  nvPrefs.end();
#else
  ensureEeprom();
  PersistedSettings current;
  EEPROM.get(0, current);
  if (memcmp(&current, &saved, sizeof(saved)) == 0)
    return;
  EEPROM.put(0, saved);
  EEPROM.commit();
#endif
}
