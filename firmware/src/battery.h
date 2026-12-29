// Turns battery voltage into a charge level and a warning state.
// It knows nothing about the hardware, so it also runs on a computer.
#pragma once

// From best to worst.
enum class BatteryState {
  None,      // The board can't measure a battery.
  UsbPower,  // Plugged in. The voltage says little about charge meanwhile.
  Normal,
  Low,       // Charge soon.
  Critical,  // Charge now.
  Empty,     // Stop, to protect the cells.
};

struct Battery {
  BatteryState state;
  int percent;  // Estimate. 0 unless running on the battery.
};

int batteryPercent(float millivolts);

// Smooths the voltage and keeps the state from flickering between two values.
class BatteryTracker {
 public:
  Battery update(int millivolts, bool usbPower);

 private:
  BatteryState state_ = BatteryState::None;
  float millivolts_ = 0;
};
