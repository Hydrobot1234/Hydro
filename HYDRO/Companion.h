#pragma once

#include <Adafruit_SSD1306.h>
#include <Preferences.h>

#include "Button.h"
#include "Face.h"
#include "Melody.h"

// The behaviour layer: decides when HYDRO blinks, looks around, changes mood,
// sleeps, reacts to being petted, and makes noise. It owns the face and the
// hardware helpers, so the main sketch stays tiny.
class Companion {
 public:
  explicit Companion(Adafruit_SSD1306 &display);

  void begin(uint32_t now);
  void update(uint32_t now);

 private:
  enum class Phase : uint8_t {
    Boot,
    Awake,
    Dozing,
    Asleep,
  };

  void handleButton(uint32_t now);
  void handleSerial(uint32_t now);
  void updateBehavior(uint32_t now);
  void updateGaze(uint32_t now);
  void updateBlink(uint32_t now);
  void updateSound(uint32_t now);
  void updateFrame(uint32_t now);

  void startMood(Mood mood, uint32_t now);
  void startReaction(uint32_t now, bool wokeUp);
  void beginSleep(uint32_t now);
  void wakeUp(uint32_t now);
  void toggleMute(uint32_t now);
  void play(const Melody &melody, uint32_t now);
  void printStatus(uint32_t now);

  Adafruit_SSD1306 &display_;
  Face face_;
  MelodyPlayer player_;
  PushButton button_;
  Preferences preferences_;

  Phase phase_ = Phase::Boot;
  uint32_t bootStart_ = 0;
  uint32_t phaseStart_ = 0;
  uint32_t lastInteraction_ = 0;
  uint32_t lastFrame_ = 0;
  uint32_t moodUntil_ = 0;
  uint32_t nextMoodAt_ = 0;
  uint32_t nextBlinkAt_ = 0;
  uint32_t nextGazeAt_ = 0;
  uint32_t reactionUntil_ = 0;
  uint32_t sleepStartedAt_ = 0;

  bool muted_ = false;
  bool reacting_ = false;
  bool dimmed_ = false;
};
