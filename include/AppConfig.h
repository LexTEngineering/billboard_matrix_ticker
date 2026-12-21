#pragma once

#define BILLBOARD_VERSION        					"0.4.4" // VERSION 0.4.4 renamed AP network, implemented auto-rotate via imu / html settings, removed some fonts.

// Waveshare ESP32-S3-Matrix hardware configuration.
#define MATRIX_WIDTH             					8
#define MATRIX_HEIGHT            					8
#define MATRIX_DATA_PIN          					14

// Capacitive touch input on GPIO4 (ESP32-S3 touch channel T4).
#define CONFIG_TOUCH_PIN                  4
#define TOUCH_ACTIVATION_THRESHOLD        50000UL
#define AP_TOUCH_HOLD_MS                  1500UL
#define APP_TOUCH_POLL_INTERVAL_MS        10UL
#define AP_SSID                  					"BillboardTicker"
#define AP_PASSWORD              					"billboard" // Change for a product build; minimum 8 characters.
#define AP_CHANNEL               					1
#define AP_MAX_CONNECTIONS       					1
#define AP_NO_CLIENT_TIMEOUT_MS 					180000UL
#define AP_HEARTBEAT_TIMEOUT_MS 					60000UL
#define AP_SESSION_POLL_INTERVAL_MS 			100UL
#define APP_GETTEEMP_POLL_INTERVAL_MS 		10000UL

// Initial thermal-protection tuning values. These are provisional software
// thresholds for the ESP32 internal sensor, not certified board/battery limits.
#define THERMAL_SAMPLE_INTERVAL_MS       	2000UL
#define THERMAL_WARNING_TEMP_C           	75.0f // 158.0Fº
#define THERMAL_PROTECTION_TEMP_C        	80.0f // 176.0Fº
#define THERMAL_RECOVERY_TEMP_C          	70.0f // 158.0Fº
// #define THERMAL_WARNING_TEMP_C        	   65.0f  // 149.0Fº // for testing...
// #define THERMAL_PROTECTION_TEMP_C     	   70.0f  // 158.0Fº // for testing...
// #define THERMAL_RECOVERY_TEMP_C       	   55.0f  // 131.0Fº // for testing...

#define THERMAL_PROTECTION_BRIGHTNESS    	60
#define THERMAL_INDICATOR_PERIOD_MS      	2000UL
#define THERMAL_INDICATOR_ON_TIME_MS     	250UL
#define AP_DISCONNECT_GRACE_MS  				 	15000UL
#define AP_EXIT_DELAY_MS        				 	900UL

// Default user-selectable matrix rotation. The setup UI displays labels 0-3;
// these map to the NeoMatrix rotation values in the dropdown options.
#define DEFAULT_MATRIX_ROTATION  2

// Hardware brightness is deliberately capped below the NeoPixel maximum.
// User settings remain a 0-100 percentage; MatrixDisplay maps that percentage
// to this hardware range.
#define MATRIX_BRIGHTNESS_LIMIT   75 // I was using 84 as the max, but 75 should keep us < 200mA when running the billboard.
#define MATRIX_BRIGHTNESS_MINIMUM 4

#define SETTINGS_BRIGHTNESS_LIMIT   100
#define SETTINGS_BRIGHTNESS_MINIMUM 0

#define SETTINGS_TOTAL_FONT_OPTIONS 8 // Number of selectable fonts

// Future option: wire the Adafruit Charger BFF monitor output to a suitable
// ESP32-S3 ADC GPIO and implement monitoring before changing this to 1.
#define USE_BATTERY_V_MONITORING 0

// Preferences schema version. Increment when the stored settings format changes.
#define SETTINGS_VERSION         3

// QMI8658 is connected to the Waveshare board on these I2C pins.
#define IMU_I2C_SDA_PIN          11
#define IMU_I2C_SCL_PIN          12
// #define IMU_POLL_INTERVAL_MS     100UL
// #define IMU_STABLE_SAMPLE_COUNT  5
#define IMU_POLL_INTERVAL_MS     50UL
#define IMU_STABLE_SAMPLE_COUNT  3

#define MAX_MESSAGE_LENGTH       512

// Defaults are taken from the uploaded SD-card settings files.
#define DEFAULT_MESSAGE          "Press and hold the touch pad to enter setup mode. Then, connect your wifi phone to the BillboardBroach network. Once connected, visit http://192.168.4.1 in the phone browser."
#define DEFAULT_COLOR            "RAINBOW"
#define DEFAULT_SPEED            9 // 1-10
#define DEFAULT_BRIGHTNESS       20 // 0-100 user-facing percentage
#define DEFAULT_FONT             1 // 1-8

#define MIN_H_SATURATION         70
#define MAX_H_SATURATION         256

// Physical testing on the Waveshare board confirmed NEO_RGB pixel order.
#define MATRIX_PIXEL_ORDER       NEO_RGB


