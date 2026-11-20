#include "BillboardModel.h"
#include "../../include/AppConfig.h"

namespace {
  bool isHexDigit(char c) {
      return (c >= '0' && c <= '9') ||
             (c >= 'A' && c <= 'F') ||
             (c >= 'a' && c <= 'f');
  }

  bool isValidHexColor(const String& value) {
      if (value.length() != 7 || value[0] != '#') {
          return false;
      }

      for (uint8_t i = 1; i < 7; ++i) {
          if (!isHexDigit(value[i])) {
              return false;
          }
      }
      return true;
  }
}

BillboardModel::BillboardModel() {
    setDefaults();
}

void BillboardModel::setDefaults() {
    message = DEFAULT_MESSAGE;
    color = DEFAULT_COLOR;
    speed = DEFAULT_SPEED;
    brightness = DEFAULT_BRIGHTNESS;
    fontId = DEFAULT_FONT;
}

void BillboardModel::sanitize() {
    if (message.length() == 0) {
        message = DEFAULT_MESSAGE;
    }

    if (message.length() > MAX_MESSAGE_LENGTH) {
        message.remove(MAX_MESSAGE_LENGTH);
    }

    color.trim();
    color.toUpperCase();

    const bool namedColor =
        color == "RAINBOW" ||
        color == "RANDOM"  ||
        color == "REDS"    ||
        color == "GREENS"  ||
        color == "BLUES";

    if (!namedColor && !isValidHexColor(color)) {
        color = DEFAULT_COLOR;
    }

    if (speed < 1 || speed > 10) {
        speed = DEFAULT_SPEED;
    }

    if (brightness < SETTINGS_BRIGHTNESS_MINIMUM || brightness > SETTINGS_BRIGHTNESS_LIMIT) {
        brightness = DEFAULT_BRIGHTNESS;
    }
    // we need to interpolate the brightens from 1-100 to MATRIX_BRIGHTNESS_MINIMUM-MATRIX_BRIGHTNESS_LIMIT
    brightness = map(brightness,0,100,MATRIX_BRIGHTNESS_MINIMUM,MATRIX_BRIGHTNESS_LIMIT);

    if (fontId < 1 || fontId > 4) {
        fontId = DEFAULT_FONT;
    }
}
