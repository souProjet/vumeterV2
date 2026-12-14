#include "button_input.h"

#if defined(ARDUINO_ARCH_ESP32)

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "led_layout.h"

volatile bool g_buttonProfileTogglePending = false;
volatile bool g_buttonModeAdvancePending = false;

static constexpr int kBtnPressed = LOW;
static constexpr uint32_t kDebounceMs = 35;
static constexpr uint32_t kPollPeriodMs = 5;

namespace
{
bool debouncedClick(int pin, int &lastReading, int &stableState, unsigned long &debounceMs,
                    bool &armed)
{
  const int reading = digitalRead(pin);
  if (reading != lastReading)
    debounceMs = millis();
  lastReading = reading;

  if ((millis() - debounceMs) < kDebounceMs)
    return false;

  if (reading == stableState)
    return false;

  stableState = reading;
  if (stableState == kBtnPressed)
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
  const int pin1 = VUMETER_BTN1;
  const int pin2 = VUMETER_BTN2;

  int profileLast = HIGH, profileStable = HIGH;
  unsigned long profileDb = 0;
  bool profileArmed = true;

  int modeLast = HIGH, modeStable = HIGH;
  unsigned long modeDb = 0;
  bool modeArmed = true;

  profileLast = profileStable = digitalRead(pin2);
  modeLast = modeStable = digitalRead(pin1);

  for (;;)
  {
    if (debouncedClick(pin1, modeLast, modeStable, modeDb, modeArmed))
    {
      g_buttonModeAdvancePending = true;
    }
    if (debouncedClick(pin2, profileLast, profileStable, profileDb, profileArmed))
    {
      g_buttonProfileTogglePending = true;
    }
    vTaskDelay(pdMS_TO_TICKS(kPollPeriodMs));
  }
}
} // namespace

void startButtonPollTaskOnCore0()
{
  xTaskCreatePinnedToCore(buttonPollTask, "buttons", 3072, nullptr, 6, nullptr, 0);
}

#endif
