#include "Melody.h"

#include "Animation.h"

namespace {

// Note names make the melodies below readable at a glance.
constexpr uint16_t C5 = 523;
constexpr uint16_t D5 = 587;
constexpr uint16_t E5 = 659;
constexpr uint16_t F5 = 698;
constexpr uint16_t G5 = 784;
constexpr uint16_t A5 = 880;
constexpr uint16_t B5 = 988;
constexpr uint16_t C6 = 1047;
constexpr uint16_t D6 = 1175;
constexpr uint16_t E6 = 1319;
constexpr uint16_t G6 = 1568;
constexpr uint16_t A6 = 1760;

const Note kBoot[] = {
    {E5, 80, 20},  {G5, 80, 20},  {B5, 80, 20},  {E6, 150, 40},
    {B5, 55, 15},  {E6, 220, 80},
};

const Note kPet[] = {
    {C6, 45, 10},
    {E6, 45, 10},
    {G6, 110, 45},
};

const Note kWake[] = {
    {C5, 65, 15},
    {E5, 65, 15},
    {G5, 75, 15},
    {C6, 170, 60},
};

const Note kSleep[] = {
    {G5, 130, 30},
    {E5, 150, 40},
    {C5, 240, 90},
};

const Note kHappy[] = {
    {B5, 45, 15},
    {E6, 90, 40},
};

const Note kCurious[] = {
    {A5, 55, 15},
    {D6, 110, 40},
};

const Note kExcited[] = {
    {C6, 35, 10},
    {E6, 35, 10},
    {G6, 35, 10},
    {E6, 45, 10},
    {G6, 80, 35},
};

const Note kSleepy[] = {
    {E5, 120, 30},
    {C5, 180, 70},
};

const Note kMuteOn[] = {
    {A5, 55, 10},
    {E5, 90, 30},
};

const Note kMuteOff[] = {
    {E5, 55, 10},
    {A5, 90, 30},
};

template <typename T, size_t N>
constexpr uint8_t countOf(const T (&)[N]) {
  return static_cast<uint8_t>(N);
}

}  // namespace

namespace melodies {

const Melody boot{kBoot, countOf(kBoot)};
const Melody pet{kPet, countOf(kPet)};
const Melody wake{kWake, countOf(kWake)};
const Melody sleep{kSleep, countOf(kSleep)};
const Melody happy{kHappy, countOf(kHappy)};
const Melody curious{kCurious, countOf(kCurious)};
const Melody excited{kExcited, countOf(kExcited)};
const Melody sleepy{kSleepy, countOf(kSleepy)};
const Melody muteOn{kMuteOn, countOf(kMuteOn)};
const Melody muteOff{kMuteOff, countOf(kMuteOff)};

}  // namespace melodies

void MelodyPlayer::play(const Melody &melody, uint32_t now) {
  stop();
  if (melody.notes == nullptr || melody.length == 0) {
    return;
  }

  melody_ = melody;
  index_ = 0;
  startNote(now);
}

void MelodyPlayer::stop() {
  noTone(pin_);
  melody_ = {nullptr, 0};
  index_ = 0;
  sounding_ = false;
}

void MelodyPlayer::update(uint32_t now) {
  if (melody_.notes == nullptr || !anim::reached(now, deadline_)) {
    return;
  }

  if (sounding_) {
    noTone(pin_);
    sounding_ = false;
    deadline_ = now + melody_.notes[index_].gapMs;
    return;
  }

  ++index_;
  if (index_ >= melody_.length) {
    stop();
    return;
  }

  startNote(now);
}

void MelodyPlayer::startNote(uint32_t now) {
  const Note &note = melody_.notes[index_];
  sounding_ = note.frequency != 0;
  if (sounding_) {
    tone(pin_, note.frequency);
  }
  deadline_ = now + note.onMs;
}
