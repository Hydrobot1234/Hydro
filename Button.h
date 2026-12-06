#pragma once

#include <Arduino.h>

// Debounced momentary button with tap and long-press events.
//
// The pin is wired to GND and uses the internal pull-up. A tap is reported on
// release; a long press is reported as soon as the hold threshold is crossed,
// so the UI can react without waiting for the user to let go.
class PushButton {
 public:
  enum class Event : uint8_t { None, Tap, LongPress };

  explicit PushButton(uint8_t pin) : pin_(pin) {}

  void begin();
  Event update(uint32_t now);
  bool isDown() const { return stableDown_; }

 private:
  uint8_t pin_;
  bool lastReading_ = false;
  bool stableDown_ = false;
  bool longPressSent_ = false;
  uint32_t lastChangeAt_ = 0;
  uint32_t pressedAt_ = 0;
};
