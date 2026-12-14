#include "esp32_tasks.h"

#if defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "web_control.h"

static void webLoopTask(void *)
{
  for (;;)
  {
    loopWebServer();
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void startWebTaskOnCore0()
{
  xTaskCreatePinnedToCore(webLoopTask, "webnet", 10240, nullptr, 5, nullptr, 0);
}

#else

void startWebTaskOnCore0() {}

#endif
