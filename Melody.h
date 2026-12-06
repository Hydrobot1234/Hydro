#pragma once

#include <Arduino.h>

// A single buzzer note. A frequency of 0 is a rest.
struct Note {
  uint16_t frequency;
  uint16_t onMs;
  uint16_t gapMs;
};

// A melody is just a view over a Note array.
struct Melody {
  const Note *notes;
  uint8_t length;
};

// Named cues used by the companion. Defined in Melody.cpp.
namespace melodies {
extern const Melody boot;
extern const Melody pet;
extern const Melody wake;
extern const Melody sleep;
extern const Melody happy;
extern const Melody curious;
extern const Melody excited;
extern const Melody sleepy;
extern const Melody muteOn;
extern const Melody muteOff;
}  // namespace melodies

// Non-blocking monophonic player. Call update() often; it never delays.
class MelodyPlayer {
 public:
  explicit MelodyPlayer(uint8_t pin) : pin_(pin) {}

  void play(const Melody &melody, uint32_t now);
  void stop();
  bool isPlaying() const { return melody_.notes != nullptr; }
  void update(uint32_t now);

 private:
  void startNote(uint32_t now);

  uint8_t pin_;
  Melody melody_{nullptr, 0};
  uint8_t index_ = 0;
  bool sounding_ = false;
  uint32_t deadline_ = 0;
};
