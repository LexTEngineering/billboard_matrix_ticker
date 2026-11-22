#include "Billboard.h"
#include "../../include/AppConfig.h"

#include "../fonts/PicopixelLex.h"
#include "../fonts/lexdigital_6pT.h"
#include "../fonts/TeachersPet_7px.h"
//#include "../fonts/lexdigital_76pt7b.h"
#include "../fonts/Org_01_mod.h"
#include "../fonts/FixedBold_8px.h"
#include "../fonts/FixedV01_8px.h"
#include "../fonts/FixedV03_8px.h"
#include "../fonts/Kharon4aBold_5px.h"
#include "../fonts/Kharon4aV01_5px.h"
#include "../fonts/SwfitSlmFw_7px.h"
#include "../fonts/SwfitSlmFw_8px.h"
#include "../fonts/SwfitV01_7px.h"
#include "../fonts/SwfitV01_8px.h"
#include "../fonts/SwfitV02_7px.h"
#include "../fonts/SwfitV02_8px.h"
#include "../fonts/TeachersPetBold_7px.h"

Billboard::Billboard(MatrixDisplay& display, BillboardModel& model) : display_(display), model_(model) {
}

void Billboard::begin() {
    applySettings();
}

void Billboard::applySettings() {
    model_.sanitize();
    selectFonts();
    calculateTextWidth();

    // Original speed control: 1 is slowest, 10 is fastest.
    scrollIntervalMs_ = static_cast<uint16_t>(
        map(model_.speed, 1, 11, 200, 11));

    randomSaturation_ = static_cast<uint8_t>(
        random(MIN_H_SATURATION, MAX_H_SATURATION));

    if (model_.color == "RANDOM") {
        textColor_ = getRandomSkewedColor(random(0, 3));
    } else if (model_.color.startsWith("#")) {
        textColor_ = parseHexColor(model_.color);
    } else {
        textColor_ = display_.matrix().Color(255, 255, 255);
    }

    // Restart the message from its beginning after a settings change.
    textX_ = MATRIX_WIDTH + 1;
    nextFrameAt_ = millis();
    updateTextColor();
    renderCurrentFrame();
}

void Billboard::update(uint32_t now) {

    if (static_cast<int32_t>(now - nextFrameAt_) < 0) {
        return;
    }

    nextFrameAt_ = now + scrollIntervalMs_;
    --textX_;

    if (textX_ <= -static_cast<int16_t>(textWidth_)) {
        textX_ = MATRIX_WIDTH + 1;

        randomSaturation_ = static_cast<uint8_t>(
            random(MIN_H_SATURATION, MAX_H_SATURATION));

        if (model_.color == "RANDOM") {
            textColor_ = getRandomSkewedColor(random(0, 3));
        }
    }

    updateTextColor();
    renderCurrentFrame();
}

void Billboard::selectFonts() {
    const GFXfont* selectedFont = &PicopixelLex;

    switch (model_.fontId) {
        
      case 1:
        selectedFont = &PicopixelLex;
        textY_ = 5;
				break;

      case 2:
        selectedFont = &lexdigital_6pT;
        textY_ = 6;
				break;

      case 3:
        selectedFont = &TeachersPet_7px;
        textY_ = 7;
				break;

      case 4:
        selectedFont = &Org_01_mod;
        textY_ = 5;
				break;

      case 5:
				selectedFont = &FixedBold_8px;
        textY_ = 7;
				break;
				
      case 6:
				selectedFont = &FixedV01_8px;
        textY_ = 7;
				break;
				
      case 7:
				selectedFont = &FixedV03_8px;
        textY_ = 7;
				break;
				
      case 8:
				selectedFont = &Kharon4aBold_5px;
        textY_ = 7;
				break;
				
      case 9:
				selectedFont = &Kharon4aV01_5px;
        textY_ = 7;
				break;
				
      case 10:
				selectedFont = &SwfitSlmFw_7px;
        textY_ = 7;
				break;
				
      case 11:
				selectedFont = &SwfitSlmFw_8px;
        textY_ = 7;
				break;
				
      case 12:
				selectedFont = &SwfitV01_7px;
        textY_ = 7;
				break;
				
      case 13:
				selectedFont = &SwfitV01_8px;
        textY_ = 7;
				break;
				
      case 14:
				selectedFont = &SwfitV02_7px;
        textY_ = 7;
				break;
				
      case 15:
				selectedFont = &SwfitV02_8px;
        textY_ = 7;
				break;
      
      case 16:
        selectedFont = &TeachersPetBold_7px;
        textY_ = 7;
				break;
			
      default:
          selectedFont = &PicopixelLex;
          textY_ = 5;
          break;
    }

    display_.matrix().setFont(selectedFont);
    display_.canvas().setFont(selectedFont);
    display_.matrix().setTextWrap(false);
    display_.canvas().setTextWrap(false);
}

void Billboard::calculateTextWidth() {
    int16_t x = 0;
    int16_t y = 0;
    uint16_t width = 0;
    uint16_t height = 0;

    display_.matrix().getTextBounds(
        model_.message.c_str(), 0, textY_,
        &x, &y, &width, &height);

    textWidth_ = width;
}

void Billboard::updateTextColor() {
    if (model_.color == "RAINBOW") {
        textColor_ = colorWheelContained(0);
    } else if (model_.color == "REDS") {
        // Matches the original SD loader's REDS selection (legacy function
        // name is misleading: this formula produces red-to-yellow tones).
        textColor_ = colorWheelGreenYellow(randomSaturation_);
    } else if (model_.color == "GREENS") {
        // Matches the original SD loader's GREENS selection (green-to-yellow).
        textColor_ = colorWheelRedOrange(randomSaturation_);
    } else if (model_.color == "BLUES") {
        textColor_ = colorWheelBluePurple(randomSaturation_);
    }
    // RANDOM changes at the beginning of each message pass.
    // A #RRGGBB color remains constant.
}

void Billboard::renderCurrentFrame() {
    GFXcanvas16& canvas = display_.canvas();

    canvas.fillScreen(0);
    canvas.setCursor(textX_, textY_);
    canvas.setTextWrap(false);
    canvas.setTextColor(textColor_);
    canvas.print(model_.message);

    display_.drawCanvas();
}

uint16_t Billboard::colorWheelContained(uint8_t resetCounter) {
    static uint8_t counter = static_cast<uint8_t>(random(0, 256));

    if (resetCounter == 1) {
        counter = static_cast<uint8_t>(random(0, 256));
    }

    uint8_t wheelPosition = 255 - counter;
    ++counter;

    if (wheelPosition < 85) {
        return display_.matrix().Color(
            255 - wheelPosition * 3, 0, wheelPosition * 3);
    }

    if (wheelPosition < 170) {
        wheelPosition -= 85;
        return display_.matrix().Color(
            0, wheelPosition * 3, 255 - wheelPosition * 3);
    }

    wheelPosition -= 170;
    return display_.matrix().Color(
        wheelPosition * 3, 255 - wheelPosition * 3, 0);
}

uint16_t Billboard::colorWheelRedOrange(uint8_t saturation) {
  static uint8_t counter = static_cast<uint8_t>(random(0, 256));
  const uint8_t position = counter++;

  const uint8_t ramp =
      (position < 128) ? position * 2 : (255 - position) * 2;

  const uint8_t green = saturation;
  const uint8_t red = (ramp * saturation) >> 8;
  return display_.matrix().Color(red, green, 0);
}

uint16_t Billboard::colorWheelBluePurple(uint8_t saturation) {
    static uint8_t counter = static_cast<uint8_t>(random(0, 256));
    const uint8_t position = counter++;

    const uint8_t ramp =
        (position < 128) ? position * 2 : (255 - position) * 2;

    const uint8_t blue = saturation;
    const uint8_t red = (ramp * saturation) >> 8;
    const uint8_t green = random(0, 10);

    return display_.matrix().Color(red, green, blue);
}

uint16_t Billboard::colorWheelGreenYellow(uint8_t saturation) {
  static uint8_t counter = static_cast<uint8_t>(random(0, 256));
  const uint8_t position = counter++;

  const uint8_t ramp =
      (position < 128) ? position * 2 : (255 - position) * 2;

  const uint8_t red = saturation;
  const uint8_t green = (ramp * saturation) >> 8;

  return display_.matrix().Color(red, green, 0);
}

uint16_t Billboard::getRandomSkewedColor(uint8_t skew) {
    uint8_t red;
    uint8_t green;
    uint8_t blue;

    switch (skew) {
        case 0:  // red-skewed
            red = random(127, 255);
            green = random(12, 180);
            blue = random(12, 180);
            break;

        case 1:  // green-skewed
            red = random(12, 180);
            green = random(127, 255);
            blue = random(12, 180);
            break;

        case 2:  // blue-skewed
            red = random(12, 180);
            green = random(12, 180);
            blue = random(127, 255);
            break;

        default:
            red = random(12, 255);
            green = random(12, 255);
            blue = random(12, 255);
            break;
    }

    return display_.matrix().Color(red, green, blue);
}

uint16_t Billboard::parseHexColor(const String& hexColor) {
    if (hexColor.length() != 7 || hexColor[0] != '#') {
        return display_.matrix().Color(255, 255, 255);
    }

    const uint32_t rgb = strtoul(hexColor.c_str() + 1, nullptr, 16);

    const uint8_t red = (rgb >> 16) & 0xFF;
    const uint8_t green = (rgb >> 8) & 0xFF;
    const uint8_t blue = rgb & 0xFF;

    return display_.matrix().Color(red, green, blue);
}
