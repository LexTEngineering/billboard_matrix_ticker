# Billboard — Waveshare ESP32-S3-Matrix

A class-based Arduino application port of the original RP2350 scrolling billboard
to the [Waveshare ESP32-S3-Matrix](https://www.waveshare.com/esp32-s3-matrix.htm) (8×8 RGB LED matrix).

This project implements the scrolling display, configurable message appearance,
ESP32 Preferences/NVS settings, and an initial browser-based configuration
session over a temporary Wi-Fi SoftAP. Battery monitoring is not implemented — this is mean as a desktop type billboard display.

## Hardware

- Board: Waveshare ESP32-S3-Matrix
- MCU: ESP32-S3
- LED matrix: 8×8 RGB LEDs
- Matrix data GPIO: 14
- Arduino IDE board selection used for this project: **ESP32S3 Dev Module**
- Matrix rotation: user-selectable in the browser setup page; default NeoMatrix
  rotation is `2` (displayed as label `0`).
- Pixel order: `MATRIX_PIXEL_ORDER` in `include/AppConfig.h` (currently `NEO_RGB`)
- Configuration touch input: GPIO4 (ESP32-S3 touch channel T4); hold for 1.5 seconds to toggle configuration mode on/off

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
| `DeviceConfigSession` | Owns SoftAP lifecycle, browser heartbeat timeout, disconnect grace period, and delayed exit |
| `WebConfigServer` | Owns HTTP routes and browser-based settings UI; validates and applies settings |
| `ThermalRunaway` | Samples the ESP32 internal temperature estimate and manages normal, warning, and protection states |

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

`WebConfigServer` updates the same live `BillboardModel`; it persists accepted
changes through `SettingsPrefStorage` and asks `Billboard` to redraw immediately.

## Settings persistence

`SettingsPrefStorage::begin()` returns whether the Preferences namespace opened
successfully. When it does, `App::begin()` loads the saved settings into the
model. Browser Apply operations persist accepted settings to NVS, and those
settings are loaded again after reboot. The settings schema migration from
version 1 preserves existing user settings and initializes the new matrix
rotation preference to the previous hardcoded orientation. If Preferences
cannot be opened, the model retains its compiled defaults.

## Default settings

Current defaults are defined in `include/AppConfig.h`:

| Setting | Current default | Validated range / values |
|---|---:|---|
| Message | `DEFAULT_MESSAGE` | Non-empty; truncated to `MAX_MESSAGE_LENGTH` |
| Color | `RAINBOW` | `RAINBOW`, `RANDOM`, `REDS`, `GREENS`, `BLUES`, or `#RRGGBB` |
| Speed | 9 | 1–10 |
| Brightness | 20 | 0–100 percentage |
| Font ID | 1 | 1–8 accepted by `BillboardModel::sanitize()` |
| Matrix rotation | 2 | NeoMatrix values 0–3; UI labels 0–3 map to values 2, 3, 0, 1 |

The original text settings files are retained under
`reference_original_settings/` as reference material; the current application
reads its defaults from `AppConfig.h`, not from those text files.

### Fonts

The current build exposes eight font IDs. The selection mapping and included
headers are defined in `src/billboard/Billboard.cpp`; the browser dropdown is
in `src/network/web_config_page.h`.

| Font ID | Font |
|---:|---|
| 1 | `PicopixelLex` |
| 2 | `lexdigital_6pT` |
| 3 | `Org_01_mod` |
| 4 | `FixedBold_8px` |
| 5 | `Kharon4aBold_5px` |
| 6 | `Kharon4aV01_5px` |
| 7 | `SwfitSlmFw_7px` |
| 8 | `SwfitSlmFw_8px` |

Font baselines, spacing, and glyph coverage should be checked on the 8×8
matrix.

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
`NEO_RGB`, confirmed by physical testing on the Waveshare board. If colors
appear incorrect after a future wiring or library change, verify pixel order and
the color-function routing together.

The current `Billboard::updateTextColor()` routes `REDS` to
`colorWheelGreenYellow()` and `GREENS` to `colorWheelRedOrange()`. These routes
are intentionally preserved from the supplied, user-tested revision. If the
pixel-order setting is later corrected, re-test these named color modes rather
than assuming the compensating swap is still needed.

## Serial diagnostics

The sketch starts Serial at 115200 baud in `setup()`.

The current source emits:
- `BILLBOARD_VERSION` from `App::begin()`.
- `Pref Msg` from `SettingsPrefStorage::load()` when Preferences loading succeeds.
- `Chip Temperature` from `App::printChipTemperature()` at the diagnostic interval.
- `[THERMAL]` state transitions from `ThermalRunaway`.
- `[MEMORY]` free heap, largest free block, and loop-task stack high-water mark.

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

## Browser configuration mode

Touch the GPIO4 touch pad and hold for 1.5 seconds to toggle the
configuration access point. When the AP is inactive, a long press starts it.
Release the touch pad, then touch and hold it again for 1.5 seconds to stop the
HTTP server and disconnect the AP. Each hold triggers only once; the touch pad
does not need to remain touched after the action. The matrix continues scrolling and draws
the configuration perimeter while configuration mode is active.

Connect to the Wi-Fi network configured in `include/AppConfig.h`:

- SSID: `AP_SSID` (default `BillboardBroach`)
- Password: `AP_PASSWORD` (currently `billboard`; replace the shared development credential before product release)
- Configuration page: `http://192.168.4.1`

The touch activation threshold is defined by `TOUCH_ACTIVATION_THRESHOLD` in
`include/AppConfig.h`. The browser page loads the current message, color, speed, brightness, font, and
matrix rotation. The rotation dropdown displays labels 0–3, mapped to NeoMatrix
rotation values 2, 3, 0, and 1 respectively.
The message field accepts up to `MAX_MESSAGE_LENGTH` characters (currently 512)
and displays four lines at a time. **Apply changes** validates the submitted
values, writes them to Preferences/NVS,
updates the live model, changes the display brightness, and restarts the message
scroll from its beginning. The AP remains active so the user can make multiple
adjustments. The page includes named color modes and a custom `#RRGGBB` color.

The browser sends a heartbeat every 10 seconds. If the browser disappears while
the phone remains associated with Wi-Fi, the heartbeat expires after 60 seconds
and a 15-second grace period begins. If the phone disconnects from the AP, the
same grace period is used. A phone that joins Wi-Fi but never opens the page is
also timed out. An AP that never gets a client is retired after 180 seconds.
The explicit **Exit and disconnect** button schedules shutdown after the
HTTP response has been sent. These values are configurable in `AppConfig.h`.

`DeviceConfigSession` is intentionally independent of billboard settings and
HTTP route implementation. It manages SoftAP/session lifecycle only;
`WebConfigServer` owns the HTTP endpoints and product-specific settings behavior.
This separation is intended to make the session manager reusable in another
ESP32 product. The current implementation supports one connected station.

The current source loads Preferences at startup when the namespace opens
successfully. Browser Apply operations save accepted settings to NVS, and those
settings are loaded again after reboot.

![Billboard Ticker HTML Interface](images/html_interface.png)

## Brightness mapping

The user-facing brightness setting is an integer percentage from 0 to 100.
`BillboardModel` validates and retains that percentage unchanged, and
`SettingsPrefStorage` persists the same value. `MatrixDisplay::setBrightnessFromSetting()`
performs the hardware conversion at the display boundary, mapping 0–100 to the
configured hardware range (`MATRIX_BRIGHTNESS_MINIMUM` 2 through
`MATRIX_BRIGHTNESS_LIMIT` 80). This keeps UI values, model state, and stored
Preferences values in the same units and prevents repeated sanitization from
remapping an already-converted value.

## Thermal protection — first implementation

`ThermalRunaway` is a small application service that samples the ESP32-S3
internal temperature estimate every `THERMAL_SAMPLE_INTERVAL_MS` (currently
2 seconds). It reports three states:

| State | Initial threshold | Behavior |
|---|---:|---|
| Normal | Below 75 °C | Normal billboard rendering and user brightness |
| Warning | 75 °C | Serial warning; normal display behavior continues |
| Protection | 80 °C | Matrix output is suppressed except for a brief, dim-red 2×2 center indicator every 4 seconds; hardware brightness is capped at 8 |

Protection uses hysteresis: it remains active until the internal reading falls
to or below `THERMAL_RECOVERY_TEMP_C` (currently 70 °C). The display then
returns to the user's configured brightness and normal billboard rendering.
Thresholds, sampling interval, indicator cadence, and protection brightness
are defined in `include/AppConfig.h`.

**Important limitations:** this is an initial firmware response, not a
certified thermal safety system or a true hardware shutdown. The ESP32 internal
sensor estimates MCU silicon temperature; it does not measure the LED matrix,
battery, or power circuitry, and it is not calibrated as a board-temperature
sensor. The initial 75/80/70 °C values are provisional engineering starting
points, not guaranteed safe limits. Validate them with repeatable physical
tests and independent temperature measurements near the suspected hot
components. This software cannot protect against a failed sensor, a disconnected
battery, or a hardware fault that prevents the MCU from running.

The ordinary `Chip Temperature` diagnostic remains at its existing 10-second
interval; thermal state sampling is independent and more frequent.

## Future work intentionally not implemented

- Optional battery monitoring.
- Per-device SoftAP credentials and a secure provisioning/onboarding flow before product release.
- More complete browser/AP session testing on hardware, including phone sleep,
  Wi-Fi roaming, and repeated apply/exit cycles.
- Enclosure thermal characterization and validation/refinement of the initial software thermal-protection thresholds.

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
- [ ] Test BOOT hold, AP connection, repeated Apply operations, explicit Exit,
      browser close, phone Wi-Fi disconnect, and automatic timeout.
- [ ] Verify that the configuration perimeter remains visible without
      compromising message legibility on the 8×8 matrix.
