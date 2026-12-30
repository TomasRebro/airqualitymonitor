// Watches the button, on boards that have one. A press switches the display's
// frontlight, and holding it for 10 seconds asks to turn the monitor off.
#pragma once

// countHold: whether a button that is down already may turn the monitor off.
void startLight(bool on, bool countHold);
bool isLightOn();
bool isTurnOffAsked();
void stopLight();  // Before deep sleep.
