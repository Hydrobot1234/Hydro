#include "Face.h"

#include <math.h>

#include "Animation.h"

namespace {

struct BubbleSpec {
  int8_t x;
  uint8_t radius;
  float speed;  // pixels per second
  float phase;  // starting offset in the 82 px loop
};

// Bubbles live in the margins, outside the eyes (which span x = 20..108).
const BubbleSpec kBubbles[] = {
    {9, 2, 14.0f, 0.0f},
    {16, 1, 19.0f, 23.0f},
    {112, 2, 16.0f, 41.0f},
    {119, 1, 21.0f, 9.0f},
};

constexpr uint8_t kBubbleCount = sizeof(kBubbles) / sizeof(kBubbles[0]);

// Boot timeline, in milliseconds from the first frame.
constexpr uint32_t kBootBlankMs = 220;
constexpr uint32_t kBootOpenMs = 500;
constexpr uint32_t kBootBlinkAtMs = 760;
constexpr uint32_t kBootBlinkMs = 180;
constexpr uint32_t kBootWordmarkAtMs = 980;
constexpr uint32_t kBootWordmarkUntilMs = 2200;

}  // namespace

Face::Face(Adafruit_SSD1306 &display) : display_(display) {}

void Face::setMood(Mood mood) {
  mood_ = mood;
}

void Face::setGaze(float x, float y) {
  targetGazeX_ = x;
  targetGazeY_ = y;
}

void Face::setTilt(float tilt) {
  targetTilt_ = tilt;
}

void Face::setExcitement(float excitement) {
  excitement_ = anim::clamp01(excitement);
}

void Face::setLoved(bool loved, uint32_t now) {
  if (loved) {
    // Restart the pop-in and the floating-heart stream on every pet.
    lovedAt_ = now;
  }
  loved_ = loved;
}

void Face::setSleeping(bool sleeping) {
  sleeping_ = sleeping;
}

void Face::startBlink(BlinkKind kind, uint32_t now) {
  blinkActive_ = true;
  blinkKind_ = kind;
  blinkStart_ = now;
}

void Face::setMuted(bool muted) {
  muted_ = muted;
}

void Face::showSoundNotice(bool muted, uint32_t now) {
  noticeActive_ = true;
  noticeMuted_ = muted;
  noticeUntil_ = now + cfg::kMuteNoticeMs;
}

// ---------------------------------------------------------------------------
// Expression model
// ---------------------------------------------------------------------------
Face::EyeStyle Face::styleFor(Mood mood, bool leftEye) {
  switch (mood) {
    case Mood::Happy:
      // Closed, upward arches, sitting a little lower than the open eyes so
      // they read as a smile rather than eyebrows.
      return {cfg::kEyeWidth, cfg::kEyeHeight, cfg::kEyeRadius, 1.0f, 0.0f, 0.0f, 9.0f,
              0.0f, 6.0f};

    case Mood::Curious:
      // Deliberately asymmetric: one small, slightly lidded eye and one wide
      // eye. The slant reads as a raised brow.
      if (leftEye) {
        return {33.0f, 36.0f, 13.0f, 0.12f, 0.0f, 3.0f, 0.0f, 0.0f, -2.0f};
      }
      return {43.0f, 47.0f, 16.0f, 0.0f, 0.0f, -2.0f, 0.0f, 0.0f, 1.0f};

    case Mood::Sleepy:
      // Half-closed, bottom-heavy eyes.
      return {cfg::kEyeWidth, cfg::kEyeHeight, cfg::kEyeRadius, 0.50f, 0.05f, 0.0f, -1.5f,
              0.0f, 2.0f};

    case Mood::Excited:
      // Wider and taller, with a tight gap.
      return {42.0f, 46.0f, 16.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f};

    default:
      return {cfg::kEyeWidth, cfg::kEyeHeight, cfg::kEyeRadius, 0.0f, 0.0f, 0.0f, 0.0f,
              0.0f, 0.0f};
  }
}

Face::EyeStyle Face::sleepingStyle() {
  // A relaxed, clearly downward bow.
  return {cfg::kEyeWidth, cfg::kEyeHeight, cfg::kEyeRadius, 1.0f, 0.0f, 0.0f, -3.5f,
          0.0f, 2.0f};
}

Face::EyeStyle Face::blendStyles(const EyeStyle &a, const EyeStyle &b, float t) {
  EyeStyle result;
  result.width = anim::lerp(a.width, b.width, t);
  result.height = anim::lerp(a.height, b.height, t);
  result.radius = anim::lerp(a.radius, b.radius, t);
  result.topLid = anim::lerp(a.topLid, b.topLid, t);
  result.bottomLid = anim::lerp(a.bottomLid, b.bottomLid, t);
  result.slant = anim::lerp(a.slant, b.slant, t);
  result.bend = anim::lerp(a.bend, b.bend, t);
  result.offsetX = anim::lerp(a.offsetX, b.offsetX, t);
  result.offsetY = anim::lerp(a.offsetY, b.offsetY, t);
  return result;
}

void Face::update(uint32_t now) {
  if (!hasUpdated_) {
    // First frame after boot: start at the target instead of growing from a
    // zero-sized eye.
    hasUpdated_ = true;
    lastUpdate_ = now;
    currentLeft_ = styleFor(mood_, true);
    currentRight_ = styleFor(mood_, false);
    if (sleeping_) {
      currentLeft_ = sleepingStyle();
      currentRight_ = sleepingStyle();
    }
  }

  float dt = static_cast<float>(now - lastUpdate_) / 1000.0f;
  lastUpdate_ = now;
  if (dt < 0.0f) {
    dt = 0.0f;
  } else if (dt > cfg::kMaxFrameDt) {
    dt = cfg::kMaxFrameDt;
  }

  updateExpression(dt);

  ambientTime_ += dt * (sleeping_ ? 0.35f : 1.0f);
  excitement_ = anim::smoothTowards(excitement_, 0.0f, dt, 0.9f);
  gazeX_ = anim::smoothTowards(gazeX_, targetGazeX_, dt, 0.055f);
  gazeY_ = anim::smoothTowards(gazeY_, targetGazeY_, dt, 0.070f);
  tilt_ = anim::smoothTowards(tilt_, targetTilt_, dt, 0.140f);
}

void Face::updateExpression(float dt) {
  EyeStyle goalLeft = styleFor(mood_, true);
  EyeStyle goalRight = styleFor(mood_, false);
  if (sleeping_) {
    goalLeft = sleepingStyle();
    goalRight = sleepingStyle();
  }

  // ~85 ms time constant: quick enough to feel alive, slow enough to morph.
  const float t = 1.0f - expf(-dt / 0.085f);
  currentLeft_ = blendStyles(currentLeft_, goalLeft, t);
  currentRight_ = blendStyles(currentRight_, goalRight, t);
}

float Face::blinkClosure(uint32_t now) const {
  if (!blinkActive_) {
    return 0.0f;
  }

  const uint32_t duration = cfg::kBlinkDurationMs;
  const uint32_t gap = cfg::kDoubleBlinkGapMs;
  const uint32_t elapsed = now - blinkStart_;

  if (blinkKind_ == BlinkKind::Double) {
    if (elapsed < duration) {
      return anim::blinkEnvelope(elapsed, duration);
    }
    if (elapsed < duration + gap) {
      return 0.0f;
    }
    if (elapsed < 2 * duration + gap) {
      return anim::blinkEnvelope(elapsed - duration - gap, duration);
    }
    return 0.0f;
  }

  if (elapsed < duration) {
    return anim::blinkEnvelope(elapsed, duration);
  }
  return 0.0f;
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------
void Face::render(uint32_t now) {
  display_.clearDisplay();

  if (cfg::kEnableBubbles) {
    drawBubbles();
  }

  if (mood_ == Mood::Excited && !loved_ && !sleeping_) {
    drawSparkles(now);
  }

  drawEyes(now);
  drawFloatingHearts(now);

  if (sleeping_) {
    drawSleepingZs(now);
  } else if (mood_ == Mood::Sleepy) {
    display_.setTextSize(1);
    display_.setTextColor(SSD1306_WHITE);
    display_.setCursor(110, 14);
    display_.print(F("z"));
  }

  drawMuteOverlay(now);
  display_.display();
}

void Face::renderBoot(uint32_t bootAgeMs) {
  display_.clearDisplay();

  // 1. Blank pause while the panel settles.
  if (bootAgeMs < kBootBlankMs) {
    display_.display();
    return;
  }

  // 2. Eyes grow open from a thin line, then blink once.
  if (bootAgeMs < kBootWordmarkAtMs) {
    const float t = anim::clamp01((bootAgeMs - kBootBlankMs) / static_cast<float>(kBootOpenMs));
    const float openness = anim::easeOutCubic(t);

    EyeStyle style = {cfg::kEyeWidth, cfg::kEyeHeight, cfg::kEyeRadius,
                      0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f};
    style.topLid = (1.0f - openness) * 0.5f;
    style.bottomLid = (1.0f - openness) * 0.5f;

    float closure = 0.0f;
    if (bootAgeMs > kBootBlinkAtMs) {
      closure = anim::blinkEnvelope(bootAgeMs - kBootBlinkAtMs, kBootBlinkMs);
    }

    drawEye(style, cfg::kEyeLeftCx, cfg::kEyeCenterY, closure);
    drawEye(style, cfg::kEyeRightCx, cfg::kEyeCenterY, closure);
    display_.display();
    return;
  }

  // 3. Wordmark.
  if (bootAgeMs < kBootWordmarkUntilMs) {
    display_.setTextColor(SSD1306_WHITE);
    display_.setTextSize(2);
    drawCenteredText("HYDRO", 17);
    display_.setTextSize(1);
    drawCenteredText("stay hydrated", 40);
    display_.drawFastHLine(44, 52, 40, SSD1306_WHITE);
    display_.display();
    return;
  }

  // 4. Short blank before the live face.
  display_.display();
}

void Face::drawEyes(uint32_t now) {
  EyeStyle left = currentLeft_;
  EyeStyle right = currentRight_;

  float bob;
  if (sleeping_) {
    bob = anim::wave(now, 4200.0f) * 0.6f;
  } else if (mood_ == Mood::Excited) {
    bob = anim::wave(now, 140.0f) * 1.5f + anim::wave(now, 430.0f, 1.3f) * 0.5f;
  } else if (mood_ == Mood::Happy) {
    bob = anim::wave(now, 1500.0f) * 0.7f;
  } else {
    bob = anim::wave(now, 2600.0f) * 0.4f;
  }

  // A short, happy shiver when HYDRO is petted or wakes up.
  bob += excitement_ * anim::wave(now, 140.0f) * 1.2f;

  const float gazeX = anim::clampf(gazeX_, -4.0f, 4.0f);
  const float gazeY = anim::clampf(gazeY_, -3.0f, 3.0f);

  left.offsetX += gazeX;
  right.offsetX += gazeX;
  left.offsetY += gazeY + bob + tilt_;
  right.offsetY += gazeY + bob - tilt_;

  if (loved_) {
    const float age = static_cast<float>(now - lovedAt_) / 160.0f;
    const float scale = anim::easeOutBack(anim::clamp01(age));
    const float pulse =
        1.0f + 0.05f * anim::wave(now, 220.0f) + 0.06f * excitement_ * anim::wave(now, 160.0f);
    const float size = 36.0f * scale * pulse;

    drawHeartEye(cfg::kEyeLeftCx + static_cast<int>(lroundf(gazeX)),
                 cfg::kEyeCenterY + static_cast<int>(lroundf(gazeY + bob)), size, now);
    drawHeartEye(cfg::kEyeRightCx + static_cast<int>(lroundf(gazeX)),
                 cfg::kEyeCenterY + static_cast<int>(lroundf(gazeY + bob)), size, now);
    return;
  }

  const float closure = blinkClosure(now);
  float leftClosure = closure;
  float rightClosure = closure;

  if (blinkKind_ == BlinkKind::WinkLeft) {
    rightClosure = 0.0f;
  } else if (blinkKind_ == BlinkKind::WinkRight) {
    leftClosure = 0.0f;
  }

  drawEye(left, cfg::kEyeLeftCx, cfg::kEyeCenterY, leftClosure);
  drawEye(right, cfg::kEyeRightCx, cfg::kEyeCenterY, rightClosure);
}

void Face::drawEye(const EyeStyle &style, int cx, int cy, float closure) {
  const float top = anim::clamp01(style.topLid + closure * 0.5f);
  const float bottom = anim::clamp01(style.bottomLid + closure * 0.5f);
  const float visible = anim::clamp01(1.0f - top - bottom);

  const int width = max(4, static_cast<int>(lroundf(style.width)));
  const int height = max(4, static_cast<int>(lroundf(style.height)));
  const int radius = min(static_cast<int>(lroundf(style.radius)), min(width / 2, height / 2));
  const int left = cx - width / 2 + static_cast<int>(lroundf(style.offsetX));
  const int topY = cy - height / 2 + static_cast<int>(lroundf(style.offsetY));

  const float closedness = 1.0f - visible;

  // Once the eye is almost shut, switch from a clipped capsule to a thick
  // curved stroke. Scaling the bend by closedness makes the transition
  // continuous instead of a visible pop.
  if (closedness > 0.86f) {
    const float bend = style.bend * anim::smoothstep(0.86f, 1.0f, closedness);
    const float thickness = 3.0f + min(2.5f, fabsf(bend) * 0.28f);
    drawClosedEye(cx + static_cast<int>(lroundf(style.offsetX)),
                  cy + static_cast<int>(lroundf(style.offsetY)), style.width, bend,
                  thickness);
    return;
  }

  display_.fillRoundRect(left, topY, width, height, radius, SSD1306_WHITE);

  const int topCut = static_cast<int>(lroundf(top * height));
  const int bottomCut = static_cast<int>(lroundf(bottom * height));
  const int slant = static_cast<int>(lroundf(style.slant));

  // Black lids are drawn on top of the white capsule. This keeps the bottom
  // rounded while giving the top the straight edge of a real eyelid.
  for (int x = 0; x < width; x++) {
    const float t = (width > 1) ? static_cast<float>(x) / static_cast<float>(width - 1) : 0.5f;

    const int lidY = topY + topCut + static_cast<int>(lroundf(slant * (t - 0.5f)));
    if (lidY > topY) {
      display_.drawFastVLine(left + x, topY, lidY - topY, SSD1306_BLACK);
    }

    const int bottomY = topY + height - bottomCut;
    if (bottomY < topY + height) {
      display_.drawFastVLine(left + x, bottomY, topY + height - bottomY, SSD1306_BLACK);
    }
  }
}

void Face::drawClosedEye(int cx, int cy, float width, float bend, float thickness) {
  const int half = max(2, static_cast<int>(lroundf(width / 2.0f)));
  const int radius = max(1, static_cast<int>(lroundf(thickness / 2.0f)));

  for (int x = -half; x <= half; x++) {
    const float n = static_cast<float>(x) / static_cast<float>(half);
    const float y = cy - bend * (1.0f - n * n);
    display_.drawFastVLine(cx + x, static_cast<int>(lroundf(y)) - radius,
                           radius * 2 + 1, SSD1306_WHITE);
  }

  // Round caps.
  display_.fillCircle(cx - half, cy, radius, SSD1306_WHITE);
  display_.fillCircle(cx + half, cy, radius, SSD1306_WHITE);
}

void Face::drawHeartEye(int cx, int cy, float size, uint32_t now) {
  if (size < 2.0f) {
    return;
  }

  const float pulse = 1.0f + 0.06f * anim::wave(now, 240.0f);
  const int width = max(4, static_cast<int>(lroundf(size * pulse)));
  const int height = max(4, static_cast<int>(lroundf(size * 0.88f * pulse)));
  drawHeartShape(cx, cy, width, height);
}

void Face::drawHeartShape(int cx, int cy, int width, int height) {
  // Two lobes and a point. At OLED resolution this reads as a heart more
  // clearly than the implicit heart curve, whose notch is too shallow.
  const int lobe = max(1, width / 4);
  const int lobeY = -height / 2 + lobe;

  display_.fillCircle(cx - lobe, cy + lobeY, lobe, SSD1306_WHITE);
  display_.fillCircle(cx + lobe, cy + lobeY, lobe, SSD1306_WHITE);
  display_.fillTriangle(cx - 2 * lobe, cy + lobeY, cx + 2 * lobe, cy + lobeY, cx,
                       cy + height / 2, SSD1306_WHITE);
}

void Face::drawBubbles() {
  for (uint8_t i = 0; i < kBubbleCount; i++) {
    const BubbleSpec &bubble = kBubbles[i];
    const float y = 68.0f - fmodf(ambientTime_ * bubble.speed + bubble.phase, 82.0f);
    const float wobble = sinf(ambientTime_ * 1.3f + i * 1.7f) * 1.5f;
    const int x = bubble.x + static_cast<int>(lroundf(wobble));
    const int iy = static_cast<int>(lroundf(y));

    if (iy < -4 || iy > 66) {
      continue;
    }

    if (bubble.radius >= 2) {
      display_.drawCircle(x, iy, bubble.radius, SSD1306_WHITE);
      display_.drawPixel(x - 1, iy - 1, SSD1306_WHITE);
    } else {
      display_.drawPixel(x, iy, SSD1306_WHITE);
    }
  }
}

void Face::drawSparkles(uint32_t now) {
  const int sparkleX[3] = {13, 115, 112};
  const int sparkleY[3] = {16, 13, 51};

  for (int i = 0; i < 3; i++) {
    const float phase = static_cast<float>(i) * 2.1f;
    const int radius =
        1 + static_cast<int>(lroundf((anim::wave(now, 260.0f, phase) + 1.0f) * 1.5f));
    const int x = sparkleX[i];
    const int y = sparkleY[i] + static_cast<int>(lroundf(anim::wave(now, 1300.0f, phase)));

    display_.drawFastHLine(x - radius, y, radius * 2 + 1, SSD1306_WHITE);
    display_.drawFastVLine(x, y - radius, radius * 2 + 1, SSD1306_WHITE);

    if (radius >= 3) {
      display_.drawPixel(x - 1, y - 1, SSD1306_WHITE);
      display_.drawPixel(x + 1, y - 1, SSD1306_WHITE);
      display_.drawPixel(x - 1, y + 1, SSD1306_WHITE);
      display_.drawPixel(x + 1, y + 1, SSD1306_WHITE);
    }
  }
}

void Face::drawFloatingHearts(uint32_t now) {
  if (!loved_) {
    return;
  }

  const uint32_t age = now - lovedAt_;
  const int baseX[6] = {8, 17, 110, 119, 4, 123};

  for (int i = 0; i < 6; i++) {
    const float rise = fmodf(static_cast<float>(age) * 0.028f + i * 11.0f, 46.0f);
    const int y = 58 - static_cast<int>(lroundf(rise));
    if (y < 2) {
      continue;
    }
    const int x =
        baseX[i] + static_cast<int>(lroundf(sinf(age / 300.0f + i * 1.4f) * 2.0f));
    drawHeartShape(x, y, 6, 6);
  }
}

void Face::drawSleepingZs(uint32_t now) {
  display_.setTextSize(1);
  display_.setTextColor(SSD1306_WHITE);

  for (int i = 0; i < 3; i++) {
    const float phase = fmodf(ambientTime_ * 0.35f + i * 0.33f, 1.0f);
    const int y = 26 - static_cast<int>(lroundf(phase * 16.0f));
    if (y < 2) {
      continue;
    }
    const int x = 111 + i * 4 + static_cast<int>(lroundf(sinf(ambientTime_ * 1.1f + i)));
    display_.setCursor(x, y);
    display_.print(F("z"));
  }
}

void Face::drawMuteOverlay(uint32_t now) {
  if (muted_) {
    // Small speaker-with-cross icon in the top-left corner.
    display_.fillRect(3, 4, 3, 5, SSD1306_WHITE);
    display_.fillTriangle(5, 4, 10, 1, 10, 11, SSD1306_WHITE);
    display_.drawLine(11, 3, 14, 9, SSD1306_WHITE);
    display_.drawLine(14, 3, 11, 9, SSD1306_WHITE);
  }

  if (noticeActive_) {
    if (anim::reached(now, noticeUntil_)) {
      noticeActive_ = false;
    } else {
      // Bottom strip: keeps the eyes and the top of the face clear.
      display_.fillRect(0, cfg::kScreenHeight - 8, cfg::kScreenWidth, 8, SSD1306_BLACK);
      display_.setTextSize(1);
      display_.setTextColor(SSD1306_WHITE);
      drawCenteredText(noticeMuted_ ? "MUTED" : "SOUND ON", cfg::kScreenHeight - 8);
    }
  }
}

void Face::drawCenteredText(const char *text, int y) {
  int16_t x1;
  int16_t y1;
  uint16_t width;
  uint16_t height;
  display_.getTextBounds(text, 0, 0, &x1, &y1, &width, &height);
  display_.setCursor((cfg::kScreenWidth - static_cast<int16_t>(width)) / 2, y);
  display_.print(text);
}
