// Sleeping on the custom board, to make the batteries last.
#pragma once

#include <stdint.h>

bool onUsbPower();
bool wokenByButton();  // From deep sleep.

// Switches the SEN63C's power. The pin holds its state while the chip sleeps.
void powerSensor(bool on);

// Waits, asleep if possible. The button's light keeps working.
void waitAsleep(uint32_t ms);

// Uses the least power. The program restarts afterwards: at the latest after
// maxSeconds (0: no limit), or earlier when USB is plugged in or, if
// wakeOnButton is set, when the button is pressed.
void deepSleep(uint32_t maxSeconds, bool wakeOnButton);
