#pragma once

void calibrateMicAtBoot();
void resetAnimationState();
void runSoundMode();
void runAmbientMode();
void runDemoMode();
void demoJumpTo(uint8_t step);
void demoAdvance(int8_t delta);
