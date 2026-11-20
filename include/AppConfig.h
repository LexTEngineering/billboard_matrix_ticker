#pragma once

#define BILLBOARD_VERSION        "0.1.0" // VERSION

// Waveshare ESP32-S3-Matrix hardware configuration.
#define MATRIX_WIDTH             8

// Waveshare ESP32-S3-Matrix hardware configuration.
#define MATRIX_WIDTH             8
#define MATRIX_HEIGHT            8
#define MATRIX_DATA_PIN          14

// Retained from the original billboard's orientation.
// Change to 0, 1, 2, or 3 if the physical scrolling direction needs adjustment.
#define MATRIX_ROTATION          1

// The Waveshare board warns that excessive LED brightness can cause overheating.
// The original brightness curve is retained but capped for this first hardware port.
#define MATRIX_BRIGHTNESS_LIMIT  80

// Future option: wire the Adafruit Charger BFF monitor output to a suitable
// ESP32-S3 ADC GPIO and implement monitoring before changing this to 1.
#define USE_BATTERY_V_MONITORING 0

// Preferences schema version. Increment when the stored settings format changes.
#define SETTINGS_VERSION         1

#define MAX_MESSAGE_LENGTH       512

// Defaults are taken from the uploaded SD-card settings files.
#define DEFAULT_MESSAGE          "--- HELLO THE QUICK BROWN FOX JUMPED OVER THE LAZY DOG. --- The quick brown fox jumped over the lazy dog."
#define DEFAULT_COLOR            "REDS"
#define DEFAULT_SPEED            9 // 1-10
#define DEFAULT_BRIGHTNESS       2 // 1-10
#define DEFAULT_FONT             3 // 1-4

#define MIN_H_SATURATION         70
#define MAX_H_SATURATION         256

// Original NeoMatrix pixel order retained as the initial setting.
// If RGB colors appear swapped on the Waveshare board, change NEO_GRB to NEO_RGB.
#define MATRIX_PIXEL_ORDER       NEO_GRB
