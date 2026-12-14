#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#else
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
typedef ESP8266WebServer WebServer;
#endif
#include <ArduinoOTA.h>
#include <FastLED.h>
#include "app_state.h"
#include "web_control.h"
#include "web_index.h"
#include "wifi_config.h"
#include "power_utils.h"
#include "sync_udp.h"
#include "modes_extended.h"

extern unsigned int sampleavg;
extern int peakspersec;

WebServer server(80);

static bool wifiReady = false;
volatile bool g_syncStateChanged = false;

static void setupOta()
{
  ArduinoOTA.setHostname(MDNS_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);

  ArduinoOTA.onStart([]() {
    otaInProgress = true;
    FastLED.clear(true);
    Serial.println(F("OTA demarrage"));
  });
  ArduinoOTA.onEnd([]() {
    otaInProgress = false;
    Serial.println(F("OTA termine"));
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    Serial.printf("OTA %u%%\r", (done * 100) / total);
  });
  ArduinoOTA.onError([](ota_error_t err) {
    otaInProgress = false;
    Serial.printf("OTA erreur %u\n", err);
  });

  ArduinoOTA.begin();
  Serial.println(F("OTA pret (port 3232 sur ESP32)"));
}

static void handleRoot()
{
  server.send_P(200, "text/html", WEB_INDEX_HTML);
}

static void applySettings()
{
  if (server.hasArg("mode"))
  {
    int m = server.arg("mode").toInt();
    if (m >= 0 && m < (int)NB_MODE)
      activeMode = (uint8_t)m;
  }
  if (server.hasArg("ambientMode"))
  {
    int a = server.arg("ambientMode").toInt();
    if (a >= 0 && a < (int)NB_AMBIENT)
      ambientMode = (uint8_t)a;
  }
  if (server.hasArg("brightness"))
  {
    int b = server.arg("brightness").toInt();
    ledBrightness = (uint8_t)constrain(b, 10, 200);
    FastLED.setBrightness(ledBrightness);
  }
  if (server.hasArg("sensitivity"))
  {
    int s = server.arg("sensitivity").toInt();
    inputCeiling = (uint16_t)constrain(s, 80, 1023);
  }
  if (server.hasArg("beat"))
  {
    int bt = server.arg("beat").toInt();
    beatThreshold = (uint8_t)constrain(bt, 5, 80);
  }
  if (server.hasArg("profile"))
  {
    const String p = server.arg("profile");
    if (p == "sound")
    {
      demoMode = false;
      soundProfile = true;
    }
    else if (p == "normal")
    {
      demoMode = false;
      soundProfile = false;
    }
    else if (p == "demo")
    {
      demoMode = true;
      demoJumpTo(0);
    }
  }
  if (server.hasArg("demoSec"))
  {
    demoSec = (uint8_t)constrain(server.arg("demoSec").toInt(), 3, 15);
  }
  if (server.hasArg("demoStep"))
  {
    demoMode = true;
    demoJumpTo((uint8_t)constrain(server.arg("demoStep").toInt(), 0, (int)NB_DEMO - 1));
  }
  if (server.hasArg("demoDir"))
  {
    demoMode = true;
    demoAdvance((int8_t)constrain(server.arg("demoDir").toInt(), -1, 1));
  }
  if (server.hasArg("autoCycle"))
  {
    autoCycle = (server.arg("autoCycle").toInt() != 0);
  }
  if (server.hasArg("autoCycleSec"))
  {
    int sec = server.arg("autoCycleSec").toInt();
    autoCycleSec = (uint16_t)constrain(sec, 15, 900);
  }
  if (server.hasArg("sync"))
  {
    syncEnabled = (server.arg("sync").toInt() != 0);
  }
  savePersistedSettings();
  if (server.hasArg("mode") || server.hasArg("ambientMode") || server.hasArg("brightness") ||
      server.hasArg("profile") || server.hasArg("autoCycle") || server.hasArg("autoCycleSec"))
  {
    broadcastSyncState();
  }
}

static void handleStatus()
{
  String json = F("{\"mode\":");
  json += activeMode;
  json += F(",\"brightness\":");
  json += ledBrightness;
  json += F(",\"sensitivity\":");
  json += inputCeiling;
  json += F(",\"beat\":");
  json += beatThreshold;
  json += F(",\"mic\":");
  json += lastMicPeak;
  json += F(",\"avg\":");
  json += sampleavg;
  json += F(",\"peaks\":");
  json += peakspersec;
  json += F(",\"rssi\":");
  json += wifiReady ? WiFi.RSSI() : 0;
  json += F(",\"soundProfile\":");
  json += soundProfile ? F("true") : F("false");
  json += F(",\"demoMode\":");
  json += demoMode ? F("true") : F("false");
  json += F(",\"demoStep\":");
  json += demoStep;
  json += F(",\"demoSec\":");
  json += demoSec;
  json += F(",\"ambientMode\":");
  json += ambientMode;
  json += F(",\"autoCycle\":");
  json += autoCycle ? F("true") : F("false");
  json += F(",\"autoCycleSec\":");
  json += autoCycleSec;
  json += F(",\"sync\":");
  json += syncEnabled ? F("true") : F("false");
  json += F(",\"ip\":\"");
  if (wifiReady)
    json += WiFi.localIP().toString();
  json += F("\",\"modes\":[");
  for (uint8_t i = 0; i < NB_MODE; i++)
  {
    if (i)
      json += ',';
    json += '\"';
    json += modeName(i);
    json += '\"';
  }
  json += F("],\"ambientModes\":[");
  for (uint8_t i = 0; i < NB_AMBIENT; i++)
  {
    if (i)
      json += ',';
    json += '\"';
    json += ambientModeName(i);
    json += '\"';
  }
  json += F("],\"demoModes\":[");
  for (uint8_t i = 0; i < NB_DEMO; i++)
  {
    if (i)
      json += ',';
    json += '\"';
    json += demoStepName(i);
    json += '\"';
  }
  json += F("]}");
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, F("application/json"), json);
}

static void handleSet()
{
  applySettings();
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, F("application/json"), F("{\"ok\":true}"));
}

void setupWebServer()
{
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
#if defined(ARDUINO_ARCH_ESP32)
  WiFi.setSleep(false);
#endif

#if WIFI_USE_STATIC
  {
    IPAddress ip(WIFI_STATIC_IP);
    IPAddress gw(WIFI_STATIC_GW);
    IPAddress sn(WIFI_STATIC_SN);
#if defined(ARDUINO_ARCH_ESP32)
    WiFi.config(ip, gw, sn);
#else
    WiFi.config(ip, gw, sn);
#endif
  }
#endif

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print(F("Connexion WiFi "));
  Serial.print(WIFI_SSID);
  Serial.println(F(" ..."));

  uint8_t attempt = 0;
  while (WiFi.status() != WL_CONNECTED && attempt < 60)
  {
    delay(500);
    Serial.print('.');
    attempt++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    wifiReady = true;
    Serial.print(F("Web: http://"));
    Serial.println(WiFi.localIP());
    if (MDNS.begin(MDNS_HOSTNAME))
      Serial.println(F("MDNS: http://vumeter.local"));
    else
      Serial.println(F("MDNS indisponible"));
    setupOta();
    setupSyncUdp("pillar");
  }
  else
  {
    wifiReady = false;
    Serial.println(F("Echec WiFi — modifie WIFI_SSID / WIFI_PASS dans wifi_config.h"));
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/set", HTTP_GET, handleSet);
  server.on("/api/set", HTTP_POST, handleSet);
  server.begin();
}

void loopWebServer()
{
  if (wifiReady)
  {
#if !defined(ARDUINO_ARCH_ESP32)
    MDNS.update();
#endif
    ArduinoOTA.handle();
    if (pollSyncUdp())
      g_syncStateChanged = true;
  }
  server.handleClient();
}
