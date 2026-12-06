#include "Companion.h"

#include <ctype.h>

#include "Animation.h"
#include "Config.h"

namespace {

// Mood weights: the ranges are cumulative percentages.
constexpr int kHappyWeight = 35;
constexpr int kCuriousWeight = 65;
constexpr int kExcitedWeight = 88;

constexpr int kWinkPercent = 10;
constexpr int kDoubleBlinkPercent = 22;
constexpr int kChirpPercent = 35;

}  // namespace

Companion::Companion(Adafruit_SSD1306 &display)
    : display_(display),
      face_(display),
      player_(cfg::kBuzzerPin),
      button_(cfg::kButtonPin) {}

void Companion::begin(uint32_t now) {
  pinMode(cfg::kBuzzerPin, OUTPUT);
  digitalWrite(cfg::kBuzzerPin, LOW);
  button_.begin();

  if (cfg::kRememberMute) {
    preferences_.begin("hydro", false);
    muted_ = preferences_.getBool("muted", false);
    preferences_.end();
  }
  face_.setMuted(muted_);

  phase_ = Phase::Boot;
  bootStart_ = now;
  lastInteraction_ = now;
  lastFrame_ = now - cfg::kFrameIntervalMs;
  face_.setMood(Mood::Chill);

  play(melodies::boot, now);

  Serial.println(F("HYDRO ready. Type ? for commands."));
}

void Companion::update(uint32_t now) {
  handleButton(now);

  if (cfg::kEnableSerialCommands) {
    handleSerial(now);
  }

  updateBehavior(now);
  updateSound(now);
  updateFrame(now);
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------
void Companion::handleButton(uint32_t now) {
  const PushButton::Event event = button_.update(now);
  if (event == PushButton::Event::None || phase_ == Phase::Boot) {
    return;
  }

  if (event == PushButton::Event::Tap) {
    if (phase_ == Phase::Asleep || phase_ == Phase::Dozing) {
      wakeUp(now);
    } else {
      startReaction(now, false);
    }
    return;
  }

  // Long press: wake first so the mute confirmation is visible, then toggle.
  if (phase_ == Phase::Asleep || phase_ == Phase::Dozing) {
    wakeUp(now);
  }
  toggleMute(now);
}

void Companion::handleSerial(uint32_t now) {
  while (Serial.available() > 0) {
    const int value = Serial.read();
    if (value < 0) {
      break;
    }

    switch (tolower(value)) {
      case 'p':
        if (phase_ == Phase::Asleep || phase_ == Phase::Dozing) {
          wakeUp(now);
        } else if (phase_ != Phase::Boot) {
          startReaction(now, false);
        }
        break;

      case 'b':
        face_.startBlink(BlinkKind::Normal, now);
        break;

      case 'w':
        face_.startBlink(anim::randomBetween(0, 1) == 0 ? BlinkKind::WinkLeft
                                                       : BlinkKind::WinkRight,
                         now);
        break;

      case 'm':
        if (phase_ == Phase::Awake && !reacting_) {
          Mood next = Mood::Chill;
          switch (face_.mood()) {
            case Mood::Chill:
              next = Mood::Happy;
              break;
            case Mood::Happy:
              next = Mood::Curious;
              break;
            case Mood::Curious:
              next = Mood::Sleepy;
              break;
            case Mood::Sleepy:
              next = Mood::Excited;
              break;
            default:
              next = Mood::Chill;
              break;
          }
          startMood(next, now);
        }
        break;

      case 's':
        if (phase_ == Phase::Awake) {
          beginSleep(now);
        } else if (phase_ == Phase::Asleep || phase_ == Phase::Dozing) {
          wakeUp(now);
        }
        break;

      case 'v':
        toggleMute(now);
        break;

      case '?':
        printStatus(now);
        break;

      case '\n':
      case '\r':
      case ' ':
        break;

      default:
        Serial.println(F("p=pet b=blink w=wink m=mood s=sleep v=mute ?=status"));
        break;
    }
  }
}

// ---------------------------------------------------------------------------
// Behaviour
// ---------------------------------------------------------------------------
void Companion::updateBehavior(uint32_t now) {
  if (phase_ == Phase::Boot) {
    if (anim::reached(now, bootStart_ + cfg::kBootDurationMs)) {
      phase_ = Phase::Awake;
      phaseStart_ = now;
      lastInteraction_ = now;
      face_.setMood(Mood::Happy);
      face_.setExcitement(0.8f);
      moodUntil_ = now + 2600;
      nextMoodAt_ = moodUntil_ + anim::randomBetween(6000, 12000);
      nextBlinkAt_ = now + 1800;
      nextGazeAt_ = now + 800;
      face_.setGaze(0, 0);
      face_.setTilt(0);
    }
    return;
  }

  if (reacting_ && anim::reached(now, reactionUntil_)) {
    reacting_ = false;
    face_.setLoved(false, now);
  }

  if (phase_ == Phase::Dozing) {
    face_.setGaze(0, 2);
    if (anim::reached(now, phaseStart_ + cfg::kSleepTransitionMs)) {
      phase_ = Phase::Asleep;
      sleepStartedAt_ = now;
      face_.setSleeping(true);
      face_.setGaze(0, 2);
    }
    return;
  }

  if (phase_ == Phase::Asleep) {
    face_.setGaze(0, 2);
    if (!dimmed_ && anim::reached(now, sleepStartedAt_ + cfg::kDimAfterMs)) {
      display_.dim(true);
      dimmed_ = true;
    }
    return;
  }

  // Awake.
  if (!reacting_ && anim::reached(now, lastInteraction_ + cfg::kSleepTimeoutMs)) {
    beginSleep(now);
    return;
  }

  if (!reacting_) {
    if (face_.mood() != Mood::Chill && anim::reached(now, moodUntil_)) {
      face_.setMood(Mood::Chill);
      face_.setTilt(0);
      face_.setGaze(0, 0);
      nextGazeAt_ = now + 700;
    }

    if (face_.mood() == Mood::Chill && anim::reached(now, nextMoodAt_)) {
      const int pick = anim::randomBetween(0, 99);
      Mood next = Mood::Happy;
      if (pick < kHappyWeight) {
        next = Mood::Happy;
      } else if (pick < kCuriousWeight) {
        next = Mood::Curious;
      } else if (pick < kExcitedWeight) {
        next = Mood::Excited;
      } else {
        next = Mood::Sleepy;
      }
      startMood(next, now);
    }
  }

  updateGaze(now);
  updateBlink(now);
}

void Companion::updateGaze(uint32_t now) {
  if (reacting_) {
    face_.setGaze(0, -1);
    face_.setTilt(0);
    return;
  }

  switch (face_.mood()) {
    case Mood::Happy:
      face_.setGaze(0, 0);
      face_.setTilt(0);
      break;

    case Mood::Sleepy:
      face_.setGaze(0, 2);
      face_.setTilt(0.4f);
      break;

    case Mood::Excited:
      face_.setGaze(sinf(now / 170.0f) * 3.0f, cosf(now / 230.0f) * 1.5f);
      face_.setTilt(sinf(now / 900.0f) * 0.8f);
      break;

    case Mood::Curious:
      if (anim::reached(now, nextGazeAt_)) {
        if (anim::randomBetween(0, 3) == 0) {
          face_.setGaze(0, 0);
        } else {
          face_.setGaze(anim::randomBetween(0, 1) == 0 ? -4.0f : 4.0f,
                        anim::randomBetween(0, 4) == 0 ? 0.0f : -2.0f);
        }
        face_.setTilt(anim::randomBetween(0, 1) == 0 ? 1.2f : -0.8f);
        nextGazeAt_ = now + anim::randomBetween(600, 1300);
      }
      break;

    default:
      if (anim::reached(now, nextGazeAt_)) {
        face_.setGaze(static_cast<float>(anim::randomBetween(-3, 3)),
                      static_cast<float>(anim::randomBetween(-1, 2)));
        if (anim::randomBetween(0, 4) == 0) {
          face_.setGaze(0, 0);
        }
        face_.setTilt(static_cast<float>(anim::randomBetween(-1, 1)) * 0.4f);
        nextGazeAt_ = now + anim::randomBetween(900, 2800);
      }
      break;
  }
}

void Companion::updateBlink(uint32_t now) {
  const Mood mood = face_.mood();
  if (reacting_ || mood == Mood::Happy || mood == Mood::Sleepy) {
    nextBlinkAt_ = now + 1200;
    return;
  }

  if (!anim::reached(now, nextBlinkAt_)) {
    return;
  }

  const int roll = anim::randomBetween(0, 99);
  if (roll < kWinkPercent) {
    face_.startBlink(anim::randomBetween(0, 1) == 0 ? BlinkKind::WinkLeft
                                                   : BlinkKind::WinkRight,
                     now);
  } else if (roll < kDoubleBlinkPercent) {
    face_.startBlink(BlinkKind::Double, now);
  } else {
    face_.startBlink(BlinkKind::Normal, now);
  }

  nextBlinkAt_ = now + anim::randomBetween(2400, 5600);
}

void Companion::startMood(Mood mood, uint32_t now) {
  face_.setMood(mood);

  const uint32_t duration = (mood == Mood::Sleepy) ? anim::randomBetween(5000, 7000)
                                                   : anim::randomBetween(3200, 5200);
  moodUntil_ = now + duration;
  nextMoodAt_ = moodUntil_ + anim::randomBetween(6000, 14000);
  nextGazeAt_ = now + anim::randomBetween(500, 1200);

  face_.setTilt(0);
  face_.setGaze(0, 0);

  // A small shiver makes the expression change feel like a reaction rather
  // than a slide.
  if (mood == Mood::Happy) {
    face_.setExcitement(0.45f);
  } else if (mood == Mood::Excited) {
    face_.setExcitement(0.65f);
  } else if (mood == Mood::Curious) {
    face_.setExcitement(0.25f);
  } else {
    face_.setExcitement(0.0f);
  }

  if (mood == Mood::Curious) {
    face_.setGaze(anim::randomBetween(0, 1) == 0 ? -4.0f : 4.0f, -2.0f);
    face_.setTilt(1.2f);
  } else if (mood == Mood::Sleepy) {
    face_.setGaze(0, 2);
    face_.setTilt(0.4f);
  }

  if (!muted_ && !player_.isPlaying() && anim::randomBetween(0, 99) < kChirpPercent) {
    switch (mood) {
      case Mood::Happy:
        play(melodies::happy, now);
        break;
      case Mood::Curious:
        play(melodies::curious, now);
        break;
      case Mood::Excited:
        play(melodies::excited, now);
        break;
      case Mood::Sleepy:
        play(melodies::sleepy, now);
        break;
      default:
        break;
    }
  }
}

void Companion::startReaction(uint32_t now, bool wokeUp) {
  // Defensive: any reaction should bring the panel back to full contrast.
  if (dimmed_) {
    display_.dim(false);
    dimmed_ = false;
  }

  reacting_ = true;
  reactionUntil_ = now + cfg::kReactionDurationMs;
  lastInteraction_ = now;
  phase_ = Phase::Awake;
  phaseStart_ = now;

  face_.setSleeping(false);
  face_.setMood(Mood::Happy);
  face_.setLoved(true, now);
  face_.setExcitement(1.0f);
  face_.setGaze(0, -1);
  face_.setTilt(0);

  moodUntil_ = reactionUntil_ + 1200;
  nextMoodAt_ = moodUntil_ + anim::randomBetween(6000, 12000);
  nextBlinkAt_ = reactionUntil_ + 800;

  if (wokeUp) {
    play(melodies::wake, now);
  } else {
    play(melodies::pet, now);
  }
}

void Companion::beginSleep(uint32_t now) {
  phase_ = Phase::Dozing;
  phaseStart_ = now;
  reacting_ = false;

  face_.setLoved(false, now);
  face_.setMood(Mood::Sleepy);
  face_.setGaze(0, 2);
  face_.setTilt(0.4f);

  play(melodies::sleep, now);
}

void Companion::wakeUp(uint32_t now) {
  if (dimmed_) {
    display_.dim(false);
    dimmed_ = false;
  }

  phase_ = Phase::Awake;
  phaseStart_ = now;
  face_.setSleeping(false);
  startReaction(now, true);
}

// ---------------------------------------------------------------------------
// Sound
// ---------------------------------------------------------------------------
void Companion::play(const Melody &melody, uint32_t now) {
  if (muted_) {
    player_.stop();
    return;
  }
  player_.play(melody, now);
}

void Companion::updateSound(uint32_t now) {
  player_.update(now);
}

void Companion::toggleMute(uint32_t now) {
  muted_ = !muted_;
  face_.setMuted(muted_);
  face_.showSoundNotice(muted_, now);
  lastInteraction_ = now;

  // Play the confirmation cue even when muting, so the action has feedback.
  player_.play(muted_ ? melodies::muteOn : melodies::muteOff, now);

  if (cfg::kRememberMute) {
    preferences_.begin("hydro", false);
    preferences_.putBool("muted", muted_);
    preferences_.end();
  }
}

// ---------------------------------------------------------------------------
// Frame loop
// ---------------------------------------------------------------------------
void Companion::updateFrame(uint32_t now) {
  if (!anim::reached(now, lastFrame_ + cfg::kFrameIntervalMs)) {
    return;
  }
  lastFrame_ = now;

  if (phase_ == Phase::Boot) {
    face_.renderBoot(now - bootStart_);
    return;
  }

  face_.update(now);
  face_.render(now);
}

void Companion::printStatus(uint32_t now) {
  const char *phaseName = "boot";
  switch (phase_) {
    case Phase::Awake:
      phaseName = "awake";
      break;
    case Phase::Dozing:
      phaseName = "dozing";
      break;
    case Phase::Asleep:
      phaseName = "asleep";
      break;
    default:
      break;
  }

  Serial.printf("phase=%s mood=%u muted=%d reacting=%d idle=%lus heap=%lu\n", phaseName,
                static_cast<unsigned>(face_.mood()), muted_ ? 1 : 0, reacting_ ? 1 : 0,
                static_cast<unsigned long>((now - lastInteraction_) / 1000UL),
                static_cast<unsigned long>(ESP.getFreeHeap()));
}
