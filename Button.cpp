#include "Button.h"

#include "Animation.h"
#include "Config.h"

void PushButton::begin() {
  pinMode(pin_, INPUT_PULLUP);

  // Seed the state from the real pin level so a button held during boot is
  // not mistaken for a fresh press.
  lastReading_ = (digitalRead(pin_) == LOW);
  stableDown_ = lastReading_;
  lastChangeAt_ = millis();
}

PushButton::Event PushButton::update(uint32_t now) {
  const bool reading = (digitalRead(pin_) == LOW);

  if (reading != lastReading_) {
    lastReading_ = reading;
    lastChangeAt_ = now;
  }

  if ((now - lastChangeAt_) < cfg::kButtonDebounceMs) {
    return Event::None;
  }

  if (reading != stableDown_) {
    stableDown_ = reading;
    if (stableDown_) {
      pressedAt_ = now;
      longPressSent_ = false;
    } else if (!longPressSent_) {
      return Event::Tap;
    }
  }

  if (stableDown_ && !longPressSent_ &&
      anim::reached(now, pressedAt_ + cfg::kMuteHoldMs)) {
    longPressSent_ = true;
    return Event::LongPress;
  }

  return Event::None;
}
