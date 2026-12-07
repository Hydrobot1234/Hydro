/*
 * HYDRO
 * An EMO-inspired animated desktop companion for the ESP32 + SSD1306 OLED.
 *
 * The face is deliberately minimal: two large, pupil-less rounded eyes.
 * Moods are expressed by changing their shape, position and movement, and
 * water bubbles drift up the edges of the screen.
 *
 * Hardware
 *   OLED    SSD1306 128x64 over I2C (SDA GPIO21, SCL GPIO22, 0x3C or 0x3D)
 *   Buzzer  passive buzzer on GPIO25
 *   Button  momentary push button on GPIO0 to GND (internal pull-up)
 *
 * Controls
 *   Tap           pet / wake HYDRO
 *   Hold ~0.9 s   mute / unmute
 *
 * Serial commands (115200 baud)
 *   p  pet          b  blink        w  wink
 *   m  next mood    s  sleep/wake   v  mute
 *   ?  status
 *
 * The implementation is split into small modules:
 *   Config.h      hardware, timing and geometry constants
 *   Animation.h   easing, smoothing and random helpers
 *   Melody.*      note data and the non-blocking buzzer player
 *   Button.*      debounced tap / long-press input
 *   Face.*        expression morphing and all drawing
 *   Companion.*   behaviour state machine, sound and persistence
 */

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "Companion.h"
#include "Config.h"

Adafruit_SSD1306 display(cfg::kScreenWidth, cfg::kScreenHeight, &Wire, cfg::kOledReset);
Companion hydro(display);

void setup() {
  Serial.begin(115200);

  Wire.begin(cfg::kI2cSda, cfg::kI2cScl);
  Wire.setClock(cfg::kI2cClockHz);

  if (!display.begin(SSD1306_SWITCHCAPVCC, cfg::kOledAddress) &&
      !display.begin(SSD1306_SWITCHCAPVCC, cfg::kOledAddressAlt)) {
    Serial.println(F("SSD1306 not found. Check wiring."));
    pinMode(cfg::kBuzzerPin, OUTPUT);
    while (true) {
      tone(cfg::kBuzzerPin, 880, 80);
      delay(1200);
    }
  }

  display.clearDisplay();
  display.display();

  hydro.begin(millis());
}

void loop() {
  hydro.update(millis());
  delay(1);
}
