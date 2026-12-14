#include "sync_udp.h"
#include "app_state.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <FastLED.h>

static WiFiUDP s_udp;
static const char *s_nodeId = "line";
static bool s_udpStarted = false;

void setupSyncUdp(const char *nodeId)
{
  s_nodeId = nodeId;
  if (WiFi.status() == WL_CONNECTED)
  {
    s_udpStarted = s_udp.begin(VUM_SYNC_PORT);
    if (s_udpStarted)
      Serial.printf("Sync UDP pret (port %u, node=%s)\n", VUM_SYNC_PORT, s_nodeId);
  }
}

void broadcastSyncState()
{
  if (!syncEnabled || !s_udpStarted || WiFi.status() != WL_CONNECTED)
    return;

  char buf[96];
  snprintf(buf, sizeof(buf), "VUMSYNC|%s|%u|%u|%u|%u|%u|%u",
           s_nodeId,
           soundProfile ? 1u : 0u,
           (unsigned)activeMode,
           (unsigned)ambientMode,
           (unsigned)ledBrightness,
           autoCycle ? 1u : 0u,
           (unsigned)autoCycleSec);

  IPAddress bcast(255, 255, 255, 255);
  s_udp.beginPacket(bcast, VUM_SYNC_PORT);
  s_udp.write((const uint8_t *)buf, strlen(buf));
  s_udp.endPacket();
}

bool pollSyncUdp()
{
  if (!s_udpStarted)
    return false;

  int pktSize = s_udp.parsePacket();
  if (pktSize <= 0)
    return false;

  char buf[96];
  int n = s_udp.read(buf, sizeof(buf) - 1);
  if (n <= 0)
    return false;
  buf[n] = '\0';

  if (!syncEnabled)
    return false;

  // Format : VUMSYNC|<node>|<sound>|<mode>|<amb>|<bright>|<auto>|<sec>
  if (strncmp(buf, "VUMSYNC|", 8) != 0)
    return false;

  char sender[16] = {0};
  unsigned pSound = 0, pMode = 0, pAmb = 0, pBright = 0, pAuto = 0, pSec = 60;
  int parsed = sscanf(buf + 8, "%15[^|]|%u|%u|%u|%u|%u|%u",
                      sender, &pSound, &pMode, &pAmb, &pBright, &pAuto, &pSec);
  if (parsed < 7)
    return false;

  // Ignore ses propres paquets broadcast
  if (strcmp(sender, s_nodeId) == 0)
    return false;

  bool changed = false;
  const bool newSound = (pSound != 0);
  if (soundProfile != newSound)
  {
    soundProfile = newSound;
    changed = true;
  }
  if (pMode < NB_MODE && activeMode != (uint8_t)pMode)
  {
    activeMode = (uint8_t)pMode;
    changed = true;
  }
  if (pAmb < NB_AMBIENT && ambientMode != (uint8_t)pAmb)
  {
    ambientMode = (uint8_t)pAmb;
    changed = true;
  }
  const uint8_t newBright = (uint8_t)constrain((int)pBright, 10, 200);
  if (ledBrightness != newBright)
  {
    ledBrightness = newBright;
    FastLED.setBrightness(ledBrightness);
    changed = true;
  }
  const bool newAuto = (pAuto != 0);
  if (autoCycle != newAuto)
  {
    autoCycle = newAuto;
    changed = true;
  }
  const uint16_t newSec = (uint16_t)constrain((int)pSec, 15, 900);
  if (autoCycleSec != newSec)
  {
    autoCycleSec = newSec;
    changed = true;
  }

  return changed;
}
