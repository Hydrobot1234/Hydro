#pragma once

#include <Arduino.h>
#include <esp_system.h>
#include <math.h>

// ---------------------------------------------------------------------------
// Small, dependency-free animation helpers.
//
// All of these are inline so they cost nothing to share between modules. The
// maths is deliberately float-based: the ESP32 has a hardware FPU and the
// smoothness is worth the few extra bytes.
// ---------------------------------------------------------------------------
namespace anim {

constexpr float kPi = 3.14159265358979323846f;

inline float clamp01(float value) {
  if (value < 0.0f) {
    return 0.0f;
  }
  if (value > 1.0f) {
    return 1.0f;
  }
  return value;
}

inline float clampf(float value, float low, float high) {
  if (value < low) {
    return low;
  }
  if (value > high) {
    return high;
  }
  return value;
}

inline float lerp(float a, float b, float t) {
  return a + (b - a) * t;
}

inline float smoothstep(float edge0, float edge1, float x) {
  const float t = clamp01((x - edge0) / (edge1 - edge0));
  return t * t * (3.0f - 2.0f * t);
}

inline float easeOutCubic(float t) {
  t = clamp01(t);
  const float inv = 1.0f - t;
  return 1.0f - inv * inv * inv;
}

// Overshoots slightly before settling. Used for "pop" moments such as heart
// eyes appearing or the face waking up.
inline float easeOutBack(float t) {
  t = clamp01(t);
  constexpr float c1 = 1.70158f;
  constexpr float c3 = c1 + 1.0f;
  const float p = t - 1.0f;
  return 1.0f + c3 * p * p * p + c1 * p * p;
}

// Exponential smoothing that is stable at any frame rate.
inline float smoothTowards(float current, float target, float dt, float tau) {
  if (tau <= 0.0f) {
    return target;
  }
  const float t = 1.0f - expf(-dt / tau);
  return current + (target - current) * t;
}

// Sine wave in [-1, 1] with a period expressed in milliseconds.
inline float wave(uint32_t now, float periodMs, float phase = 0.0f) {
  if (periodMs <= 0.0f) {
    return 0.0f;
  }
  return sinf((static_cast<float>(now) / periodMs) * 2.0f * kPi + phase);
}

// 0 -> 1 -> 0 over `duration` ms. The backbone of every blink.
inline float blinkEnvelope(uint32_t elapsed, uint32_t duration) {
  if (duration == 0 || elapsed >= duration) {
    return 0.0f;
  }
  return sinf((static_cast<float>(elapsed) / static_cast<float>(duration)) * kPi);
}

// Wrap-safe "now >= deadline" test for millis()-based timestamps.
inline bool reached(uint32_t now, uint32_t deadline) {
  return static_cast<int32_t>(now - deadline) >= 0;
}

// Uniform random integer in [low, high], inclusive. Rejection sampling avoids
// the bias a plain modulo would introduce.
inline int32_t randomBetween(int32_t low, int32_t high) {
  if (high <= low) {
    return low;
  }

  const uint32_t span = static_cast<uint32_t>(high - low) + 1u;
  const uint32_t threshold = static_cast<uint32_t>(0u - span) % span;
  uint32_t value;
  do {
    value = esp_random();
  } while (value < threshold);

  return low + static_cast<int32_t>(value % span);
}

inline float randomFloat(float low, float high) {
  const float unit = static_cast<float>(esp_random()) / 4294967295.0f;
  return low + (high - low) * unit;
}

}  // namespace anim
