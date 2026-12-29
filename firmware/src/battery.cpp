#include "battery.h"

namespace {

constexpr int LOW_PERCENT = 15;
constexpr int CRITICAL_PERCENT = 5;
// A warning goes away only once the charge is this far above its limit.
constexpr int RECOVERY_PERCENT = 5;
// Weight of each new measurement. The sensor's fan and the display refresh
// briefly pull the voltage down, which shouldn't set off a warning.
constexpr float SMOOTHING = 0.125f;

// Typical for one Li-ion cell at a light load. Check against a real discharge
// once the cells are chosen. 0% is well above the 2.4 V at which the
// protection circuit cuts the power, so there is energy left to say so.
constexpr struct {
  int millivolts, percent;
} CURVE[] = {
    {3200, 0},  {3380, 5},  {3470, 10}, {3580, 20}, {3650, 30},  {3710, 40},
    {3770, 50}, {3830, 60}, {3900, 70}, {3980, 80}, {4080, 90}, {4200, 100},
};
constexpr int CURVE_POINTS = sizeof(CURVE) / sizeof(CURVE[0]);

}  // namespace

int batteryPercent(float millivolts) {
  if (millivolts <= CURVE[0].millivolts) return 0;
  for (int i = 1; i < CURVE_POINTS; i++) {
    const auto& low = CURVE[i - 1];
    const auto& high = CURVE[i];
    if (millivolts >= high.millivolts) continue;
    const float position =
        (millivolts - low.millivolts) / (high.millivolts - low.millivolts);
    return low.percent + position * (high.percent - low.percent);
  }
  return 100;
}

Battery BatteryTracker::update(int millivolts, bool usbPower) {
  if (usbPower) {
    state_ = BatteryState::UsbPower;
    return {state_, 0};
  }

  // Start afresh after power-up and after unplugging USB.
  const bool first = state_ < BatteryState::Normal;
  millivolts_ =
      first ? millivolts : millivolts_ + SMOOTHING * (millivolts - millivolts_);
  const int percent = batteryPercent(millivolts_);

  const auto below = [&](BatteryState state, int limit) {
    return percent <= limit + (state_ >= state ? RECOVERY_PERCENT : 0);
  };
  if (millivolts_ <= CURVE[0].millivolts) {
    state_ = BatteryState::Empty;
  } else if (below(BatteryState::Critical, CRITICAL_PERCENT)) {
    state_ = BatteryState::Critical;
  } else if (below(BatteryState::Low, LOW_PERCENT)) {
    state_ = BatteryState::Low;
  } else {
    state_ = BatteryState::Normal;
  }
  return {state_, percent};
}
