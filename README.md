# Billboard — Waveshare ESP32-S3-Matrix

A class-based Arduino scrolling billboard for the [Waveshare ESP32-S3-Matrix](https://www.waveshare.com/esp32-s3-matrix.htm), featuring an 8×8 RGB LED matrix, browser-based configuration, persistent settings, thermal-response behavior, and optional accelerometer-based screen rotation.

The current hardware setup is intended as a small USB-powered desktop display. Battery monitoring is not implemented. The intended power source is 5 V USB, potentially from a small rechargeable battery bank.

## Hardware

- **Board:** [Waveshare ESP32-S3-Matrix](https://www.waveshare.com/esp32-s3-matrix.htm)
- **MCU:** ESP32-S3
- **LED matrix:** 8×8 RGB LEDs
- **Matrix data GPIO:** 14
- **Configuration touch input:** GPIO4 (ESP32-S3 touch channel T4); hold for 1.5 seconds to toggle configuration mode
- **IMU:** Onboard QMI8658 6-axis device; the application currently uses its accelerometer only
- **IMU I²C pins:** SDA GPIO11, SCL GPIO12
- **Arduino IDE board selection used during development:** ESP32S3 Dev Module

The default NeoMatrix rotation value is `2`. The browser interface labels the four manual orientations 0–3; those labels map to NeoMatrix rotation values 2, 3, 0, and 1.

### Thermal caution

Waveshare cautions that excessive LED brightness can heat the board. The application limits normal matrix brightness to `MATRIX_BRIGHTNESS_LIMIT` (currently 75/255). The default user brightness setting is 20 percent, mapped to the configured hardware range.

The ESP32-S3 internal temperature sensor measures the MCU silicon, not ambient temperature or the LED panel. It can help observe MCU temperature trends, but it is not a complete board, LED, battery, or power-circuit thermal monitor. Validate enclosure temperatures with independent measurements near the components of concern.

## Arduino libraries and bundled driver

Install these libraries through Arduino IDE Library Manager:

1. Adafruit NeoPixel
2. Adafruit NeoMatrix
3. Adafruit GFX Library

The project also uses ESP32 Arduino-core facilities, including `Preferences`, `Wire`, `esp_random()`, and ESP32 system APIs.

A trimmed, project-local SensorLib 0.1.6 subset is included under `src/SensorLib/` for the QMI8658. It is kept inside the sketch source tree so the project does not need to select a separately installed SensorLib copy. A return-value bug in the bundled driver's `enableAccelerometer()` method was corrected locally: `setRegisterBit()` returns a `bool`, so its result must not be compared with the integer status constant `DEV_WIRE_NONE`.

The gyroscope is not enabled or used by the current application. The bundled driver subset is included for the board's accelerometer-based orientation feature.

## Opening and building the project

1. Open `Billboard_Waveshare_ESP32S3_Matrix.ino` from this folder in Arduino IDE.
2. Select **ESP32S3 Dev Module** (or the appropriate profile for the installed ESP32 Arduino core and hardware).
3. Select the board's USB/serial port.
4. Confirm the USB CDC setting matches the connection being used. For native USB Serial on the ESP32-S3, check **Tools → USB CDC On Boot**.
5. Build and upload.

Keep the project folder and main `.ino` filename aligned if renaming the sketch. Supporting `.h` and `.cpp` files are grouped under `src/`; board/application configuration is in `include/AppConfig.h`.

## Application architecture

The `.ino` file is intentionally small. It creates one `App` object and calls its lifecycle methods:

- `setup()` starts Serial and calls `app.begin()`.
- `loop()` repeatedly calls `app.update()`.

`App` is the application coordinator. It owns the primary objects and connects them together.

| Component | Responsibility |
|---|---|
| `App` | Coordinates initialization and the main update cycle, touch input, IMU polling, and thermal response |
| `BillboardModel` | Holds live settings in RAM and sanitizes their values |
| `SettingsPrefStorage` | Loads and saves settings using ESP32 Preferences/NVS |
| `MatrixDisplay` | Wraps NeoMatrix and the drawing canvas |
| `Billboard` | Selects fonts, calculates text width, scrolls, chooses colors, and renders frames |
| `DeviceConfigSession` | Owns SoftAP lifecycle, browser heartbeat timeout, disconnect grace period, and delayed exit |
| `WebConfigServer` | Owns HTTP routes and browser-based settings UI; validates and applies settings |
| `ThermalRunaway` | Samples the ESP32 internal temperature estimate and manages normal, warning, and protection states |
| `SensorQMI8658` | Bundled QMI8658 driver used by `App` for accelerometer-based orientation detection |

`Billboard` receives references to the `MatrixDisplay` and `BillboardModel` objects owned by `App`. It therefore operates on the same live model and display rather than maintaining duplicate copies.

### Source of truth for settings

`BillboardModel` is the live source of truth while the application is running. Preferences/NVS is the persistent copy used to restore settings after reboot.

The startup flow is:

1. `App::begin()` initializes the model with defaults.
2. `SettingsPrefStorage::begin()` opens the Preferences namespace.
3. If storage initialization succeeds, `App` loads saved values into the model.
4. The model sanitizes the values.
5. The display and billboard are initialized from the model.
6. If automatic rotation is enabled in the saved settings, the application attempts to initialize the QMI8658 accelerometer.

`WebConfigServer` updates the same live `BillboardModel`; it persists accepted changes through `SettingsPrefStorage` and asks `Billboard` to redraw immediately.

## Settings persistence

`SettingsPrefStorage` stores settings in the ESP32 Preferences/NVS namespace `billboard`. Browser Apply operations persist accepted changes, and saved values are loaded again after reboot.

The current settings schema version is **3**. Migration behavior is:

- **Version 0:** treated as a fresh installation; defaults are initialized.
- **Version 1:** existing message, color, speed, brightness, and font settings are preserved; manual rotation is initialized to the current default and automatic rotation is disabled.
- **Version 2:** existing settings, including manual rotation, are preserved; automatic rotation is initialized to off.
- **Version 3:** current schema; all supported settings are loaded, including the `autoRotate` preference.

Unknown or newer schema versions are not interpreted as the current format; the application resets to defaults and saves the current schema. If Preferences cannot be opened, the model retains its compiled defaults.

## Default settings

Current defaults and limits are defined in `include/AppConfig.h` and validated by `BillboardModel`.

| Setting | Current default | Validated range / values |
|---|---:|---|
| Message | `DEFAULT_MESSAGE` | Non-empty; truncated to `MAX_MESSAGE_LENGTH` (512) |
| Color | `RAINBOW` | `RAINBOW`, `RANDOM`, `REDS`, `GREENS`, `BLUES`, or `#RRGGBB` |
| Speed | 9 | 1–10 |
| Brightness | 20 | 0–100 percent |
| Font ID | 1 | Model accepts IDs 1–8; the browser currently offers five mapped font choices (IDs 2, 5, 6, 7, and 8) |
| Manual matrix rotation | 2 | NeoMatrix values 0–3; UI labels 0–3 map to values 2, 3, 0, 1 |
| Automatic rotation | Off | Boolean; requires a working QMI8658 accelerometer |

### Fonts

The browser interface currently offers five font choices. The selection mapping and included headers are defined in `src/billboard/Billboard.cpp`; the dropdown is in `src/network/web_config_page.h`.

| Browser label | Font ID | Font header |
|---:|---:|---|
| Font 1 | 2 | `lexdigital_6pT` |
| Font 2 | 5 | `Kharon4aBold_5px` |
| Font 3 | 6 | `Kharon4aV01_5px` |
| Font 4 | 7 | `SwfitSlmFw_7px` |
| Font 5 | 8 | `SwfitSlmFw_8px` |

The model currently accepts font IDs 1–8 for validation, but the web UI exposes only the five mappings above. An unrecognized ID falls back to the default font selection. Font baselines, spacing, and glyph coverage should be checked on the 8×8 matrix.

## Color behavior

Supported model values:

- `RAINBOW`
- `RANDOM`
- `REDS`
- `GREENS`
- `BLUES`
- A custom hexadecimal RGB string in `#RRGGBB` format

The color animation functions generate colors through `Adafruit_NeoMatrix::Color()`. Physical appearance depends on pixel order and board LED wiring. `MATRIX_PIXEL_ORDER` is currently `NEO_RGB`, confirmed by physical testing on the Waveshare board.

The current `Billboard::updateTextColor()` routes `REDS` to `colorWheelGreenYellow()` and `GREENS` to `colorWheelRedOrange()`. These routes are intentionally preserved from the user-tested revision. If pixel order or color routing is changed, re-test the named color modes rather than assuming the existing compensation is still needed.

## Browser configuration mode

Touch GPIO4 and hold for 1.5 seconds to toggle the configuration access point. When the AP is inactive, a long press starts it. Release the touch pad, then touch and hold it again for 1.5 seconds to stop the HTTP server and disconnect the AP. Each hold triggers once; the touch pad does not need to remain touched after the action.

The current development access point is configured in `include/AppConfig.h`:

- **SSID:** `BillboardTicker`
- **Password:** `billboard`
- **Configuration page:** `http://192.168.4.1`

**Security note:** These are shared development credentials, not production credentials. Anyone who knows the password and is within Wi-Fi range may be able to join the configuration network. Do not reuse this password for a deployed product. Per-device credentials, authenticated provisioning, and protected credential storage are planned security work; they are not implemented in this version.

The touch activation threshold is defined by `TOUCH_ACTIVATION_THRESHOLD` in `include/AppConfig.h`. The browser page loads the current message, color, speed, brightness, font, manual rotation, and automatic-rotation setting. The message field accepts up to 512 characters and displays four lines at a time. **Apply changes** validates submitted values, writes accepted settings to Preferences/NVS, updates the live model, changes display brightness, and restarts the message scroll from its beginning. The AP remains active so multiple adjustments can be made during the session.

The browser sends a heartbeat every 10 seconds. If the browser disappears while the phone remains associated with Wi-Fi, the heartbeat expires after 60 seconds and a 15-second grace period begins. If the phone disconnects from the AP, the same grace period is used. A phone that joins Wi-Fi but never opens the page is also timed out. An AP that never gets a client is retired after 180 seconds. The **Exit and disconnect** button schedules shutdown after the HTTP response has been sent. These values are configurable in `include/AppConfig.h`.

`DeviceConfigSession` is independent of billboard settings and HTTP route implementation. It manages SoftAP/session lifecycle only; `WebConfigServer` owns the HTTP endpoints and product-specific settings behavior. The current implementation supports one connected station.

![Billboard Ticker HTML Interface](images/html_interface.png)

## Automatic screen rotation

The optional **Use Auto Rotation** setting enables orientation detection using the onboard QMI8658 accelerometer. The gyroscope is not enabled; the application uses the gravity direction measured by the accelerometer to determine one of four display orientations.

- Automatic rotation defaults to **off**, preserving manual behavior.
- When enabled, `App` initializes the QMI8658 over I²C using SDA GPIO11 and SCL GPIO12.
- The accelerometer is configured for a low-power 21 Hz output rate.
- The application checks for new data on a 50 ms polling interval and requires three consecutive matching orientation samples before changing the display rotation.
- Ambiguous, near-flat readings are ignored to reduce unwanted changes near orientation boundaries.
- The detected orientation changes the live display rotation without overwriting the saved manual rotation preference.
- When automatic rotation is disabled, the saved manual rotation is restored.
- If the IMU is not detected or initialization fails, the billboard continues using manual rotation; sensor failure does not prevent normal startup.

The axis-to-rotation mapping is based on the current physical board orientation and should be revalidated if the board mounting or enclosure orientation changes.

## Brightness mapping

The user-facing brightness setting is an integer percentage from 0 to 100. `BillboardModel` validates and retains that percentage unchanged, and `SettingsPrefStorage` persists the same value. `MatrixDisplay::setBrightnessFromSetting()` converts the percentage at the display boundary, mapping 0–100 to the configured hardware range (`MATRIX_BRIGHTNESS_MINIMUM` 4 through `MATRIX_BRIGHTNESS_LIMIT` 75). This keeps UI values, model state, and stored Preferences values in the same units.

## Thermal protection — initial implementation

`ThermalRunaway` samples the ESP32-S3 internal temperature estimate every `THERMAL_SAMPLE_INTERVAL_MS` (currently 2 seconds). It reports three states:

| State | Threshold | Behavior |
|---|---:|---|
| Normal | Below 75 °C | Normal billboard rendering and user brightness |
| Warning | 75 °C | Serial warning; normal display behavior continues |
| Protection | 80 °C | Matrix output is suppressed except for a brief, dim-red 2×2 center indicator; hardware brightness is capped at 60 |

Protection uses hysteresis: it remains active until the internal reading falls to or below `THERMAL_RECOVERY_TEMP_C` (currently 70 °C). The display then returns to the user's configured brightness and normal billboard rendering. Thresholds, sampling interval, indicator period (2 seconds), indicator on-time (250 ms), and protection brightness are defined in `include/AppConfig.h`.

**Important limitations:** this is an initial firmware response, not a certified thermal safety system or a true hardware shutdown. The ESP32 internal sensor estimates MCU silicon temperature; it does not measure the LED matrix, battery, or power circuitry, and it is not calibrated as a board-temperature sensor. The 75/80/70 °C values are provisional engineering starting points, not guaranteed safe limits. Validate them with repeatable physical tests and independent temperature measurements near suspected hot components. This software cannot protect against a failed sensor, a disconnected battery, or a hardware fault that prevents the MCU from running.

## Serial diagnostics

The sketch starts Serial at 115200 baud in `setup()`. Current source diagnostics include:

- `BILLBOARD_VERSION` from `App::begin()`.
- Preferences loading output from `SettingsPrefStorage::load()` when storage loading succeeds.
- IMU initialization, configuration, and enable status when automatic rotation is initialized.
- `Chip Temperature` and memory diagnostics where their calls are enabled in `App::update()`; memory reporting is currently commented out.
- `[THERMAL]` state transitions from `ThermalRunaway`.
- Brightness conversion values from `MatrixDisplay::setBrightnessFromSetting()`.

If no Serial output appears:

1. Set Serial Monitor to **115200 baud**.
2. Confirm the selected port is the board's current port.
3. Check **Tools → USB CDC On Boot** when using the ESP32-S3 native USB port.
4. Keep Serial Monitor open before resetting the board; early boot output can be missed if the host connects after messages are sent.
5. Temporarily add a recognizable `Serial.println()` immediately after `Serial.begin(115200)` and another at the beginning of `App::begin()` to determine whether the issue is in Serial transport or later application code.

A bounded wait for USB Serial can be useful during debugging, but avoid an unbounded `while (!Serial)` in a product build because it can prevent standalone startup when no computer is connected.

## Planned security work

The current SoftAP credentials are development-only. The following items are planned for product hardening and are not implemented in the current firmware:

- **Per-device credentials:** replace the shared development SSID/password arrangement with unique credentials for each device.
- **Secure provisioning and onboarding:** define how an owner obtains the initial credentials, joins the configuration network, and completes first-time setup.
- **Authenticated credential changes:** require appropriate authorization before changing AP credentials or other protected configuration.
- **Protected credential storage:** move credentials out of compiled-in defaults and store them using ESP-IDF NVS encryption, with encryption keys protected as part of the device provisioning process.
- **Recovery and reset procedure:** provide a deliberate physical recovery path for an owner who loses access, without exposing a universal shared password.
- **Production hardware security:** evaluate and document ESP32-S3 Flash Encryption and Secure Boot, including manufacturing, key provisioning, firmware update, and recovery procedures before enabling irreversible eFuse settings on production devices.

These are planned engineering tasks, not claims that the current development build already provides encrypted storage, secure boot, flash encryption, or production-grade access control.

## Initial hardware validation checklist

- [ ] Confirm upload and startup.
- [ ] Confirm orientation and scrolling direction.
- [ ] Test all five browser font choices and verify baselines and legibility.
- [ ] Verify `REDS`, `GREENS`, `BLUES`, `RAINBOW`, `RANDOM`, and custom hex colors.
- [ ] Check brightness settings; increase brightness cautiously.
- [ ] Test manual rotation and all four automatic orientations.
- [ ] Confirm automatic rotation does not overwrite the saved manual rotation.
- [ ] Confirm the billboard falls back to manual rotation if the IMU is unavailable.
- [ ] Measure temperature at the ESP32-S3 module, LED matrix, and power section after a repeatable warm-up period.
- [ ] Repeat thermal checks in the intended enclosure, not only on the open development board.
- [ ] Test GPIO4 hold, AP connection, repeated Apply operations, explicit Exit, browser close, phone Wi-Fi disconnect, and automatic timeout.
- [ ] Verify the four-corner configuration indicator remains visible without compromising message legibility on the 8×8 matrix.
