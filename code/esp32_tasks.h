#pragma once

// ESP32 : lance loopWebServer() sur le cœur 0 ; ESP8266 : no-op (loop() appelle loopWebServer).
void startWebTaskOnCore0();
