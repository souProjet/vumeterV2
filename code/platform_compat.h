#pragma once

#include <Arduino.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <esp_system.h>

inline void printResetReason()
{
  esp_reset_reason_t r = esp_reset_reason();
  const char *name = "?";
  switch (r)
  {
  case ESP_RST_POWERON:
    name = "POWERON";
    break;
  case ESP_RST_EXT:
    name = "EXT";
    break;
  case ESP_RST_SW:
    name = "SW";
    break;
  case ESP_RST_PANIC:
    name = "PANIC";
    break;
  case ESP_RST_INT_WDT:
    name = "INT_WDT";
    break;
  case ESP_RST_TASK_WDT:
    name = "TASK_WDT";
    break;
  case ESP_RST_WDT:
    name = "WDT";
    break;
  case ESP_RST_DEEPSLEEP:
    name = "DEEPSLEEP";
    break;
  case ESP_RST_BROWNOUT:
    name = "BROWNOUT";
    break;
  case ESP_RST_SDIO:
    name = "SDIO";
    break;
  default:
    break;
  }
  Serial.println(name);
}

inline void platformAdcInit()
{
  analogReadResolution(10);
  analogSetAttenuation(ADC_11db);
}

#else
#include <ESP8266WiFi.h>

inline void printResetReason()
{
  Serial.println(ESP.getResetReason());
}

inline void platformAdcInit() {}
#endif
