# Billboard — Waveshare ESP32-S3-Matrix

A class-based Arduino application port of the original RP2350 scrolling billboard
to the Waveshare ESP32-S3-Matrix (8×8 RGB LED matrix).

This project currently implements the scrolling display, configurable message
appearance, and an ESP32 Preferences/NVS settings layer. Wi-Fi/AP content editing
and battery monitoring are not implemented in this version.

## Hardware

- Board: Waveshare ESP32-S3-Matrix
- MCU: ESP32-S3
- LED matrix: 8×8 RGB LEDs
- Matrix data GPIO: 14
- Arduino IDE board selection used for this project: **ESP32S3 Dev Module**
- Matrix rotation: `MATRIX_ROTATION` in `include/AppConfig.h` (currently `1`)
- Pixel order: `MATRIX_PIXEL_ORDER` in `include/AppConfig.h` (currently `NEO_GRB`)

The original 10×6 canvas was changed to 8×8. Scrolling begins just beyond the
right edge of the matrix. Font baselines and rotation are retained/adapted from
the original project and should be checked on the physical board.

### Thermal caution

Waveshare cautions that excessive LED brightness can heat the board. The
application retains the original brightness-setting curve but caps the matrix
brightness at `MATRIX_BRIGHTNESS_LIMIT` (currently 80/255). The default user
brightness setting is 2 (mapped to 16/255).

The board becoming warm is a reason to investigate, not a reason to assume a
heatsink is the solution. The LED matrix, ESP32-S3 module, and power circuitry
can each contribute heat. Check where the heat is concentrated and measure the
board temperature under repeatable conditions before designing an enclosure or
adding a heatsink. A heatsink only helps when it has a useful thermal path to
the component that is actually overheating; it does not reduce the heat being
generated.

The ESP32-S3 includes an internal temperature sensor, but it measures the
silicon temperature and is not an ambient or LED-panel temperature sensor.
It can be useful for observing MCU temperature trends, but should not be treated
as a complete board thermal-safety monitor. An external sensor or thermocouple
placed near the suspected hot component is more useful for enclosure testing.

## Arduino libraries

Install these libraries through Arduino IDE Library Manager:

1. Adafruit NeoPixel
2. Adafruit NeoMatrix
3. Adafruit GFX Library

The project also uses ESP32 Arduino-core facilities including `Preferences`,
`esp_random()`, and the ESP32 system APIs.

## Opening and building the project

1. Open `Billboard_Waveshare_ESP32S3_Matrix.ino` from this folder in Arduino IDE.
2. Select **ESP32S3 Dev Module** (or the board profile appropriate to your
   installed ESP32 Arduino core and hardware).
3. Select the correct USB/serial port.
4. Confirm the USB CDC setting matches the connection being used. With native
   USB Serial on the ESP32-S3, check **Tools → USB CDC On Boot**.
5. Build and upload.

Keep the project folder and main `.ino` filename aligned if renaming the sketch.
Supporting `.h` and `.cpp` files are grouped under `src/`; board/application
configuration is in `include/AppConfig.h`.

## Application architecture

The `.ino` file is intentionally small. It creates one `App` object and calls
its lifecycle methods:

- `setup()` starts Serial and calls `app.begin()`.
- `loop()` repeatedly calls `app.update()`.

`App` is the application coordinator. It owns the primary objects and connects
them together.

| Component | Responsibility |
|---|---|
| `App` | Coordinates initialization and the main update cycle |
| `BillboardModel` | Holds the live settings in RAM and sanitizes their values |
| `SettingsPrefStorage` | Loads and saves settings using ESP32 Preferences/NVS |
| `MatrixDisplay` | Wraps the NeoMatrix and drawing canvas |
| `Billboard` | Selects fonts, calculates text width, scrolls, chooses colors, and renders frames |

`Billboard` receives references to the `MatrixDisplay` and `BillboardModel`
objects owned by `App`. It therefore operates on the same live model and display
rather than maintaining duplicate copies.

### Source of truth for settings

`BillboardModel` is the live source of truth while the application is running.
Preferences/NVS is the persistent copy used to restore settings after reboot.

The intended startup flow is:

1. `App::begin()` initializes the model with defaults.
2. `SettingsPrefStorage::begin()` opens the Preferences namespace.
3. If storage initialization succeeds, `App` asks it to load saved values into
   the model.
4. The model sanitizes the values.
5. The display and billboard are initialized from the model.

A future web/AP interface can update the same live `BillboardModel`; saving
through `SettingsPrefStorage` would persist those changes.

## Current settings and persistence test mode

**The current source intentionally bypasses loading saved Preferences values.**
In `src/storage/SettingsPrefStorage.cpp`, `SettingsPrefStorage::begin()` calls
`preferences_.begin("billboard", false)` but then returns `false` instead of
returning `isOpen_`.

As a result, the `if (settingsPrefStorage_.begin())` condition in `App::begin()`
is false and `load(model_)` is skipped. `App::begin()` has already called
`model_.setDefaults()`, so the application starts from the defaults in
`include/AppConfig.h`. This is useful while repeatedly changing the defaults
and testing the display without previously saved values overriding them.

To restore normal loading behavior, change the return at the end of
`SettingsPrefStorage::begin()` back to:

```cpp
return isOpen_;
```

Then `App::begin()` will call `load(model_)` when Preferences opens successfully.
The Preferences namespace is currently opened even though the method returns
false; the test bypass skips the load call, rather than disabling the Preferences
driver entirely.

## Default settings

Current defaults are defined in `include/AppConfig.h`:

| Setting | Current default | Validated range / values |
|---|---:|---|
| Message | `DEFAULT_MESSAGE` | Non-empty; truncated to `MAX_MESSAGE_LENGTH` |
| Color | `REDS` | `RAINBOW`, `RANDOM`, `REDS`, `GREENS`, `BLUES`, or `#RRGGBB` |
| Speed | 9 | 1–10 |
| Brightness | 2 | 1–10 |
| Font ID | 3 | 1–3 accepted by `BillboardModel::sanitize()` |

The original text settings files are retained under
`reference_original_settings/` as reference material; the current application
reads its defaults from `AppConfig.h`, not from those text files.

### Fonts

The current `BillboardModel::sanitize()` accepts font IDs 1–3:

| Font ID | Font |
|---:|---|
| 1 | `lexdigital_75pt7b` |
| 2 | `Org_01` |
| 3 | `lexdigital_76pt7b` |

`Billboard::selectFonts()` also contains a case 4/default branch selecting
`PicopixelLex`, but the model currently sanitizes values above 3 back to
`DEFAULT_FONT`. Therefore font ID 4 is not currently reachable through the
model. If Picopixel is intended to be a selectable fourth font, update the
sanitization range and the configuration comments/default documentation
together.

## Color behavior

Supported model values:

- `RAINBOW`
- `RANDOM`
- `REDS`
- `GREENS`
- `BLUES`
- A custom hexadecimal RGB string in `#RRGGBB` format

The color animation functions generate their colors through
`Adafruit_NeoMatrix::Color()`. The physical appearance depends on the selected
pixel order and the board's LED wiring. `MATRIX_PIXEL_ORDER` is currently
`NEO_GRB`; if red and green appear interchanged on the physical matrix, verify
the pixel-order setting and the color-function routing together.

The current `Billboard::updateTextColor()` routes `REDS` to
`colorWheelGreenYellow()` and `GREENS` to `colorWheelRedOrange()`. These routes
are intentionally preserved from the supplied, user-tested revision. If the
pixel-order setting is later corrected, re-test these named color modes rather
than assuming the compensating swap is still needed.

## Serial diagnostics

The sketch starts Serial at 115200 baud in `setup()`.

The current source emits:
- `BILLBOARD_VERSION` from `App::begin()`.
- `Pref Msg` from `SettingsPrefStorage::load()`, but this message will not appear
  while the current test-mode return value skips `load()`.
- `Loooping...` from `Billboard::update()` only when the complete message has
  scrolled past the display and the next pass begins.

There are not currently Serial messages in every class method. In particular,
`Billboard::begin()` and most display/storage methods do not print diagnostics.
The `Loooping...` message may take a while to appear because it waits for the
entire message to scroll across.

If no Serial output appears at all:

1. Set the Serial Monitor to **115200 baud**.
2. Confirm the selected port is the board's current port.
3. Check **Tools → USB CDC On Boot** when using the ESP32-S3 native USB port.
4. Keep the Serial Monitor open before resetting the board; early boot output
   can be missed if the host connects after the messages are sent.
5. Temporarily add a recognizable `Serial.println()` immediately after
   `Serial.begin(115200)` and another at the beginning of `App::begin()` to
   determine whether the issue is in Serial transport or later application code.

A bounded wait for the USB Serial connection can be useful during debugging,
but avoid an unbounded `while (!Serial)` in a product build because it can
prevent standalone startup when no computer is connected.

## Brightness mapping

The user brightness setting (1–10) is converted in `App::brightnessFromSetting()`
using the retained original curve:

- 1–2: setting × 8
- 3–8: setting × 10
- 9–10: setting × 11

The result is capped at `MATRIX_BRIGHTNESS_LIMIT` (80). The current default
setting of 2 therefore maps to 16/255.

## Future work intentionally not implemented

- Boot-button entry into AP/settings mode.
- Browser-based editing and saving of the live settings model.
- Optional battery monitoring.
- Enclosure thermal characterization and, if needed, temperature monitoring.

`USE_BATTERY_V_MONITORING` is currently `0`. The earlier proposed charger-board
monitor output and its voltage scaling must be verified against the actual
wiring and selected ESP32-S3 ADC pin before implementing battery measurement.

## Initial hardware validation checklist

- [ ] Confirm upload and startup.
- [ ] Confirm orientation and scrolling direction.
- [ ] Test all supported fonts and verify their baselines/legibility.
- [ ] Verify `REDS`, `GREENS`, `BLUES`, `RAINBOW`, `RANDOM`, and custom hex colors.
- [ ] Check that brightness settings behave as expected; increase brightness
      cautiously.
- [ ] Measure temperature at the ESP32-S3 module, LED matrix, and power section
      after a repeatable warm-up period.
- [ ] Repeat thermal checks in the intended enclosure, not only on the open
      development board.
- [ ] Restore Preferences loading after default-setting experiments are complete.
