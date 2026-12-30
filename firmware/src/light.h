// Drives the display's frontlight from the button, on boards that have one.
#pragma once

void startLight(bool on = false);
bool isLightOn();
void stopLight();  // Before deep sleep.
