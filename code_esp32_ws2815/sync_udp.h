#pragma once

#include <Arduino.h>

// Port UDP local partagé entre le NodeMCU (pilier WS2812) et l'ESP32 (ligne WS2815)
#define VUM_SYNC_PORT 4210

void setupSyncUdp(const char *nodeId);
void broadcastSyncState();
// Retourne true si un état distant a été appliqué
bool pollSyncUdp();
