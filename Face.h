#pragma once

#include <Adafruit_SSD1306.h>

#include "Config.h"

// The five idle moods. Reactions such as "loved" and "asleep" are layered on
// top of the current mood so the face can morph smoothly between them.
enum class Mood : uint8_t {
  Chill,
  Happy,
  Curious,
  Sleepy,
  Excited,
};

enum class BlinkKind : uint8_t {
  Normal,
  Double,
  WinkLeft,
  WinkRight,
};

// Owns every pixel HYDRO draws. Behaviour code tells the face what to feel;
// the face decides how to interpolate and render it.
class Face {
 public:
  explicit Face(Adafruit_SSD1306 &display);

  void setMood(Mood mood);
  Mood mood() const { return mood_; }

  void setGaze(float x, float y);
  void setTilt(float tilt);
  void setExcitement(float excitement);
  void setLoved(bool loved, uint32_t now);
  void setSleeping(bool sleeping);

  void startBlink(BlinkKind kind, uint32_t now);

  void setMuted(bool muted);
  void showSoundNotice(bool muted, uint32_t now);

  void update(uint32_t now);
  void render(uint32_t now);
  void renderBoot(uint32_t bootAgeMs);

 private:
  // A complete description of one eye. Expression presets are just values of
  // this struct; transitions interpolate every field at once.
  struct EyeStyle {
    float width;
    float height;
    float radius;
    float topLid;     // 0 = open, 1 = fully covered from above
    float bottomLid;  // 0 = open, 1 = fully covered from below
    float slant;      // top-lid slope in pixels across the eye
    float bend;       // arch when closed; positive = happy
    float offsetX;
    float offsetY;
  };

  static EyeStyle styleFor(Mood mood, bool leftEye);
  static EyeStyle sleepingStyle();
  static EyeStyle blendStyles(const EyeStyle &a, const EyeStyle &b, float t);

  void updateExpression(float dt);
  float blinkClosure(uint32_t now) const;

  void drawEyes(uint32_t now);
  void drawEye(const EyeStyle &style, int cx, int cy, float closure);
  void drawClosedEye(int cx, int cy, float width, float bend, float thickness);
  void drawHeartEye(int cx, int cy, float size, uint32_t now);
  void drawHeartShape(int cx, int cy, int width, int height);

  void drawBubbles();
  void drawSparkles(uint32_t now);
  void drawFloatingHearts(uint32_t now);
  void drawSleepingZs(uint32_t now);
  void drawMuteOverlay(uint32_t now);
  void drawCenteredText(const char *text, int y);

  Adafruit_SSD1306 &display_;
  Mood mood_ = Mood::Chill;

  EyeStyle currentLeft_{};
  EyeStyle currentRight_{};
  float gazeX_ = 0.0f;
  float gazeY_ = 0.0f;
  float targetGazeX_ = 0.0f;
  float targetGazeY_ = 0.0f;
  float tilt_ = 0.0f;
  float targetTilt_ = 0.0f;
  float excitement_ = 0.0f;
  float ambientTime_ = 0.0f;

  bool loved_ = false;
  uint32_t lovedAt_ = 0;
  bool sleeping_ = false;

  bool blinkActive_ = false;
  BlinkKind blinkKind_ = BlinkKind::Normal;
  uint32_t blinkStart_ = 0;

  bool muted_ = false;
  bool noticeActive_ = false;
  bool noticeMuted_ = false;
  uint32_t noticeUntil_ = 0;

  uint32_t lastUpdate_ = 0;
  bool hasUpdated_ = false;
};
