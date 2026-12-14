#pragma once

#include <Arduino.h>

#define VUM_SYNC_PORT 4210

void setupSyncUdp(const char *nodeId);
void broadcastSyncState();
bool pollSyncUdp();
