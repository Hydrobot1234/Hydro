#pragma once

#include <Arduino.h>

// ---------------------------------------------------------------------------
// HYDRO configuration
//
// Everything tunable lives here. The rest of the sketch reads these values so
// behaviour can be changed without hunting through the renderer.
// ---------------------------------------------------------------------------
namespace cfg {

// Display -------------------------------------------------------------------
constexpr uint8_t kScreenWidth = 128;
constexpr uint8_t kScreenHeight = 64;
constexpr int8_t kOledReset = -1;
constexpr uint8_t kOledAddress = 0x3C;
constexpr uint8_t kOledAddressAlt = 0x3D;

// I2C -----------------------------------------------------------------------
constexpr uint8_t kI2cSda = 21;
constexpr uint8_t kI2cScl = 22;
constexpr uint32_t kI2cClockHz = 400000;

// Pins ----------------------------------------------------------------------
constexpr uint8_t kBuzzerPin = 25;
constexpr uint8_t kButtonPin = 0;

// Frame pacing --------------------------------------------------------------
constexpr uint32_t kFrameIntervalMs = 33;  // ~30 fps
constexpr float kMaxFrameDt = 0.10f;       // clamp after a stall

// Interaction ---------------------------------------------------------------
constexpr uint32_t kButtonDebounceMs = 25;
constexpr uint32_t kMuteHoldMs = 900;
constexpr uint32_t kMuteNoticeMs = 1400;
constexpr uint32_t kReactionDurationMs = 2600;
constexpr uint32_t kBootDurationMs = 2350;

// Blinking ------------------------------------------------------------------
constexpr uint32_t kBlinkDurationMs = 150;
constexpr uint32_t kDoubleBlinkGapMs = 90;

// Sleep ---------------------------------------------------------------------
constexpr uint32_t kSleepTimeoutMs = 4UL * 60UL * 1000UL;
constexpr uint32_t kSleepTransitionMs = 1500;
constexpr uint32_t kDimAfterMs = 20000;

// Eye geometry --------------------------------------------------------------
// Two big, pupil-less capsules with a narrow gap, like EMO's face.
constexpr int kEyeWidth = 40;
constexpr int kEyeHeight = 42;
constexpr int kEyeGap = 8;
constexpr int kEyeRadius = 15;
constexpr int kEyeCenterY = kScreenHeight / 2;
constexpr int kEyeLeftCx = (kScreenWidth - kEyeGap) / 2 - kEyeWidth / 2;
constexpr int kEyeRightCx = (kScreenWidth + kEyeGap) / 2 + kEyeWidth / 2;

// Feature switches ----------------------------------------------------------
constexpr bool kEnableBubbles = true;
constexpr bool kEnableSerialCommands = true;
constexpr bool kRememberMute = true;

}  // namespace cfg
