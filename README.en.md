# HYDRO

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform: ESP32](https://img.shields.io/badge/platform-ESP32-green.svg)](#hardware)
[![Framework: Arduino](https://img.shields.io/badge/framework-Arduino-teal.svg)](https://www.arduino.cc/)

[Español](README.md) · **English**

![HYDRO expression preview](docs/preview.png)

*Preview of the expression presets, rendered from the same eye geometry the
sketch uses.*

HYDRO is a tiny EMO-inspired animated companion for the ESP32 and a 128x64
SSD1306 OLED. Its face is deliberately minimal: two large, pupil-less eyes,
with water bubbles drifting up the edges of the screen. It blinks, winks,
glances around, changes expression, chirps through a passive buzzer, shows
heart eyes when petted, and naps after a while without attention.

The SSD1306 is monochrome, so the eyes render white rather than EMO's cyan.

> Inspired by EMO from Living.AI. This is an independent hobby project, not
> affiliated with Living.AI.

## Features

- Five idle moods ÔÇö **Chill**, **Happy**, **Curious**, **Sleepy** and
  **Excited** ÔÇö blended with smooth per-field interpolation.
- Blinks, winks, double blinks, gaze shifts, tilt, bob and sparkles.
- Heart eyes, floating hearts and a happy shiver when petted.
- Animated, non-blocking boot sequence: the eyes open from a line, blink, then
  show the wordmark.
- Non-blocking melodies on a passive buzzer, with the mute setting persisted
  in flash.
- Two-stage sleep: dozing eyes, then closed eyes and floating `z`s, with the
  panel dimmed after 20 seconds.
- Water bubbles drifting up both edges of the screen.
- Debounced tap / long-press button input.
- Serial console to trigger every behaviour without touching the hardware.
- No blocking delays in the animation, audio or input paths.

## Hardware

| Part             | ESP32 pin | Notes                                      |
| ---------------- | --------- | ------------------------------------------ |
| OLED SDA         | GPIO 21   | I2C data                                   |
| OLED SCL         | GPIO 22   | I2C clock                                  |
| OLED VCC / GND   | 3V3 / GND | Power the display from 3.3 V               |
| Buzzer +         | GPIO 25   | Passive buzzer; other leg to GND           |
| Button           | GPIO 0    | To GND; the internal pull-up is enabled    |

Use a **passive** buzzer (the sketch drives it with a square wave). All grounds
must be common. GPIO 0 is also the ESP32 boot-mode strapping pin, so avoid
holding the button while resetting or flashing the board.

## Getting started

Tested with ESP32 Arduino core **3.3.12**, Adafruit GFX Library **2.0.0** and
Adafruit SSD1306 **2.5.18**.

### Arduino IDE

1. Install the [ESP32 board package](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
   in the Arduino IDE.
2. Install these libraries from **Library Manager**:
   - Adafruit GFX Library
   - Adafruit SSD1306
3. Clone or download this repository. The sketch lives in the `HYDRO/` folder,
   which is already named to match `HYDRO.ino`, so GitHub ZIP downloads work
   as-is (even though the ZIP is called `HYDRO-main`).
4. Open `HYDRO/HYDRO.ino`, select your ESP32 board (for example **ESP32 Dev
   Module**) and port, then click **Upload**.

> Arduino requires the folder containing a sketch to have the same name as the
> `.ino` file. GitHub adds a `-main` suffix to ZIP downloads, so the sketch is
> kept inside its own `HYDRO/` folder. That way the name always matches, with
> no renaming needed.

The display address is detected at startup (0x3C, then 0x3D). The sketch uses
the ESP32 core's `Preferences` library to remember the mute setting across
resets.

### Arduino CLI

Run these commands from the repository root:

```bash
arduino-cli core install esp32:esp32 \
  --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit GFX Library" "Adafruit SSD1306"

# Compile and upload the HYDRO/ sketch folder (replace COM3 with your port).
arduino-cli compile --fqbn esp32:esp32:esp32 --upload -p COM3 HYDRO
```

On Windows, add the Arduino CLI location to your `PATH` or call the executable
by its full path.

### After flashing

Open the **Serial Monitor at 115200 baud**. You should see:

```
HYDRO ready. Type ? for commands.
```

Type `?` to print the current state, or use any of the commands below.

## Controls

- **Tap**: pet HYDRO (wakes it if it is asleep).
- **Hold for about 0.9 s**: mute or unmute the buzzer.

### Serial commands

Open the Serial Monitor at **115200 baud** and send a single character:

| Key | Action             |
| --- | ------------------ |
| `p` | Pet                |
| `b` | Blink              |
| `w` | Wink               |
| `m` | Cycle mood         |
| `s` | Sleep / wake       |
| `v` | Mute / unmute      |
| `?` | Print status       |

## Behaviour

- Two big, pupil-less rounded eyes that morph smoothly between expressions.
- **Chill**: neutral capsules with tiny gaze shifts.
- **Happy**: thick, closed smile arches.
- **Curious**: one small, slightly lidded eye and one wide eye, with a tilt.
- **Sleepy**: half-lidded eyes, a downward gaze, and a floating `z`.
- **Excited**: wider eyes, a fast bob, and twinkling sparkles.
- **Petted**: heart eyes, floating hearts, and a happy shiver.
- **Asleep**: relaxed closed eyes, slow floating `z`s, dimmed display.
- Occasional winks, double blinks, and quick saccades.
- Water bubbles drift up both edges of the screen and slow down while asleep.
- Four minutes without interaction puts HYDRO to sleep.
- A small mute icon stays visible while sound is off.

## How it works

The face is a small animation system rather than a set of fixed drawings. Each
expression is an `EyeStyle` (width, height, corner radius, top/bottom lids,
slant, closed-eye bend, offsets). Changing mood only changes the target style;
`Face::update()` interpolates every field, so transitions are smooth even
between very different shapes. Blinks and winks are layered on top as extra
lid closure, which is why they work in every mood.

The behaviour layer is a state machine (`Boot` ÔåÆ `Awake` ÔåÆ `Dozing` ÔåÆ
`Asleep`). Interaction timestamps, mood timers and melody playback are all
driven from `millis()` with wrap-safe comparisons, so nothing blocks the frame
loop.

## Repository layout

| Path                            | Responsibility                                      |
| ------------------------------- | --------------------------------------------------- |
| `HYDRO/HYDRO.ino`               | `setup()` / `loop()`, display and I2C wiring        |
| `HYDRO/Config.h`                | Pins, timings, eye geometry, feature switches       |
| `HYDRO/Animation.h`             | Easing, smoothing, blink envelope, RNG helpers      |
| `HYDRO/Melody.*`                | Note data and the non-blocking buzzer player        |
| `HYDRO/Button.*`                | Debounced tap / long-press input                    |
| `HYDRO/Face.*`                  | Expression presets, morphing, and all drawing       |
| `HYDRO/Companion.*`             | Behaviour state machine, sound, persistence, serial |
| `docs/preview.png`              | Expression preview used in this README              |
| `.github/workflows/compile.yml` | GitHub Actions build for every push                 |
| `README.md`                     | Spanish documentation                               |

## Customising

- **Pins, timings, geometry**: edit `HYDRO/Config.h`. Eye size, gap, and corner
  radius are all there, along with the frame rate and sleep timeout.
- **Expressions**: edit `Face::styleFor()` in `HYDRO/Face.cpp`. The numbers are
  plain pixels and fractions; for example, `topLid = 0.5` closes the top half
  of an eye, and `bend` controls the curve of a closed eye.
- **Melodies**: edit the `Note` arrays in `HYDRO/Melody.cpp`. Pitches are named
  at the top of the file (`C5`, `E6`, ...), and a frequency of `0` is a rest.
- **Bubbles**: adjust `kBubbles` at the top of `HYDRO/Face.cpp`.
- **Serial commands**: set `cfg::kEnableSerialCommands` to `false` for a
  smaller production build.

## Troubleshooting

- **Blank display**: check SDA/SCL, 3.3 V power, and the address (0x3C or
  0x3D). HYDRO beeps once per second if it cannot find the panel.
- **No sound**: the buzzer must be passive, not active. Long-press the button
  to make sure HYDRO is not muted; the mute setting is remembered.
- **Button does nothing**: GPIO 0 is the boot strapping pin. Do not hold the
  button while resetting or uploading.
- **Upload fails with "Failed to connect"**: hold the GPIO 0 button while the
  upload starts, or reduce the upload speed to 115200 baud. If your board has a
  dedicated **BOOT** button, hold it, tap **EN**, release **EN**, then release
  **BOOT**.
- **"Sketch file is not in a folder named HYDRO" or "missing main file"**:
  open `HYDRO/HYDRO.ino` from inside the repository. Do not open the `.ino`
  directly from a ZIP, and do not move it away from its `HYDRO/` folder.
- **Arduino IDE complains about the folder name**: make sure you opened
  `HYDRO/HYDRO.ino`, not a copy of just the `.ino` file.

## Contributing

Issues and pull requests are welcome. Please keep the sketch compiling with
`--warnings all`, preserve the existing 2-space style, and mention which board
you tested on. The GitHub Actions workflow compiles the project on every push.

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all HYDRO
```

## License

Released under the MIT License. See [LICENSE](LICENSE).

## Acknowledgements

- [EMO](https://living.ai/) by Living.AI for the minimal-face inspiration.
- Adafruit for the GFX and SSD1306 libraries.
