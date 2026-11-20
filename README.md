# Billboard — Waveshare ESP32-S3-Matrix

First class-based port of the original Xiao RP2350 billboard to the Waveshare
ESP32-S3-Matrix. This version focuses on the scrolling display and persistent
settings. It does not yet implement Wi-Fi/AP mode or battery monitoring.

## Hardware

- Board: Waveshare ESP32-S3-Matrix
- LED matrix: 8 × 8 RGB LEDs
- Matrix data GPIO: 14
- Arduino board selection: **ESP32S3 Dev Module**
- The original matrix rotation is retained as `MATRIX_ROTATION 1` in
  `include/AppConfig.h`.

Waveshare warns that excessive LED brightness can heat and damage the board.
The original brightness curve is retained, but the output is capped at 80/255
for this initial port. The default brightness setting is 3.

## Arduino libraries

Install these libraries through Arduino IDE Library Manager:

1. Adafruit NeoPixel
2. Adafruit NeoMatrix
3. Adafruit GFX Library

Waveshare's Arduino guide lists these libraries for the ESP32-S3-Matrix.

## Opening the project

Open `Billboard.ino` from this folder in Arduino IDE. Keep the folder name and
main sketch filename aligned if you rename the project.

The supporting `.h` and `.cpp` files are grouped under `src/`. The three
original custom font headers are preserved under `src/fonts/`.

## Settings and persistence

The current model lives in `src/model/BillboardModel.h`.

The model contains:

- `message`
- `color`
- `speed` (1–10)
- `brightness` (1–10)
- `fontId` (1–3)

`SettingsPrefStorage` uses the ESP32 Preferences API (NVS) to load and save these
settings. On a fresh device, the defaults are initialized from the original
uploaded text files:

- Message: `message.txt`
- Color: `color.txt`
- Speed: `speed.txt`
- Brightness: `brightness.txt`
- Font: `font.txt`

The stored schema version is `SETTINGS_VERSION` in `include/AppConfig.h`.
When the schema changes, increment that value and add a case to
`SettingsPrefStorage::migrate()`. The migration function is present now; version 0
represents a fresh device, and there is no older user-settings schema to
migrate in this first release. Unknown or newer schemas fall back to defaults
rather than being interpreted as the current format.

## Color options

- `RAINBOW`
- `RANDOM`
- `REDS`
- `GREENS`
- `BLUES`
- A custom `#RRGGBB` value

The uploaded source had a mismatch between the REDS/GREENS numeric IDs in the
SD loader and the animation switch statement. This port uses the color names
directly, avoiding that ID mismatch. The custom hex color is converted to the
NeoMatrix color format before drawing.

## Future work intentionally not included yet

- Hold BOOT while the application is running to enter AP/settings mode.
- Browser-based editing and saving of the settings model.
- Optional battery monitoring using the Adafruit Charger BFF monitor output.
  `USE_BATTERY_V_MONITORING` is currently `0`. The BFF's A2 monitor output
  measures the post-diode 5V rail through a 1:2 divider; it is not a direct
  battery-cell voltage measurement. The ESP32-S3 GPIO connection and ADC
  scaling must be checked before enabling it.

## Initial hardware checks

This project has not been compiled or tested on the physical Waveshare board
in this environment. Please test in this order:

1. Confirm the board uploads and the matrix lights.
2. Confirm orientation and scrolling direction. If needed, change
   `MATRIX_ROTATION` (0–3).
3. Confirm red, green, and blue display as their intended colors. If the
   colors are swapped, change `MATRIX_PIXEL_ORDER` from `NEO_GRB` to `NEO_RGB`.
4. Check that all three fonts fit and remain legible on the 8×8 grid.
5. Try the brightness settings cautiously and monitor board temperature.

The original canvas was 10×6. This port uses an 8×8 canvas to match the new
matrix, and begins scrolling at x = 9 (one pixel beyond the right edge).
Font baselines are retained from the original code as a starting point.
