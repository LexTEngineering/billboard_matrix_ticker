#pragma once

#define BILLBOARD_VERSION        "0.2.4" // VERSION

// Waveshare ESP32-S3-Matrix hardware configuration.
#define MATRIX_WIDTH             8
#define MATRIX_HEIGHT            8
#define MATRIX_DATA_PIN          14

// Onboard BOOT button is active-low on GPIO0. It is sampled only after startup.
#define BOOT_BUTTON_PIN          0
#define AP_BUTTON_HOLD_MS        1500UL
#define APP_BUTTON_POLL_INTERVAL_MS 10UL
#define AP_SSID                  "BillboardBroach"
#define AP_PASSWORD              "billboard" // Change for a product build; minimum 8 characters.
#define AP_CHANNEL               1
#define AP_MAX_CONNECTIONS       1
#define AP_NO_CLIENT_TIMEOUT_MS 180000UL
#define AP_HEARTBEAT_TIMEOUT_MS 60000UL
#define AP_SESSION_POLL_INTERVAL_MS 100UL
#define APP_GETTEEMP_POLL_INTERVAL_MS 10000UL
#define AP_DISCONNECT_GRACE_MS  15000UL
#define AP_EXIT_DELAY_MS        900UL

// Retained from the original billboard's orientation.
// Change to 0, 1, 2, or 3 if the physical scrolling direction needs adjustment.
#define MATRIX_ROTATION          2

// The Waveshare board warns that excessive LED brightness can cause overheating.
// The original brightness curve is retained but capped for this first hardware port.
#define MATRIX_BRIGHTNESS_LIMIT   80
#define MATRIX_BRIGHTNESS_MINIMUM 2

#define SETTINGS_BRIGHTNESS_LIMIT   100
#define SETTINGS_BRIGHTNESS_MINIMUM 1

// Future option: wire the Adafruit Charger BFF monitor output to a suitable
// ESP32-S3 ADC GPIO and implement monitoring before changing this to 1.
#define USE_BATTERY_V_MONITORING 0

// Preferences schema version. Increment when the stored settings format changes.
#define SETTINGS_VERSION         1

#define MAX_MESSAGE_LENGTH       512

// Defaults are taken from the uploaded SD-card settings files.
#define DEFAULT_MESSAGE          "--- HELLO THE QUICK BROWN FOX JUMPED OVER THE LAZY DOG. --- The quick brown fox jumped over the lazy dog."
#define DEFAULT_COLOR            "RAINBOW"
#define DEFAULT_SPEED            9 // 1-10
#define DEFAULT_BRIGHTNESS       20 // 1-100 // USED TO BE: #define DEFAULT_BRIGHTNESS       2 // 1-10
#define DEFAULT_FONT             3 // 1-4

#define MIN_H_SATURATION         70
#define MAX_H_SATURATION         256

// Original NeoMatrix pixel order retained as the initial setting.
// If RGB colors appear swapped on the Waveshare board, change NEO_GRB to NEO_RGB.
#define MATRIX_PIXEL_ORDER       NEO_RGB


