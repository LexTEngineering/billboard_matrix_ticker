#include "MatrixDisplay.h"
#include "../../include/AppConfig.h"

MatrixDisplay::MatrixDisplay()
    : matrix_(
          MATRIX_WIDTH,
          MATRIX_HEIGHT,
          MATRIX_DATA_PIN,
          NEO_MATRIX_TOP + NEO_MATRIX_LEFT +
              NEO_MATRIX_ROWS + NEO_MATRIX_PROGRESSIVE,
          MATRIX_PIXEL_ORDER + NEO_KHZ800),
      canvas_(MATRIX_WIDTH, MATRIX_HEIGHT) {
}

void MatrixDisplay::begin(uint8_t brightness) {
    matrix_.begin();
    matrix_.setRotation(MATRIX_ROTATION);
    matrix_.setBrightness(brightness);
    matrix_.setTextWrap(false);
    matrix_.clear();
    matrix_.show();
}

void MatrixDisplay::setBrightness(uint8_t brightness) {
    matrix_.setBrightness(brightness);
}

void MatrixDisplay::setBrightnessFromSetting(uint8_t setting) {
    // Preserve the original user-facing brightness curve.
    uint16_t brightness;
    if (setting <= 2) brightness = setting * 8;
    else if (setting >= 9) brightness = setting * 11;
    else brightness = setting * 10;

    if (brightness > MATRIX_BRIGHTNESS_LIMIT) brightness = MATRIX_BRIGHTNESS_LIMIT;
    matrix_.setBrightness(static_cast<uint8_t>(brightness));
}

void MatrixDisplay::setConfigurationIndicator(bool enabled) {
    configurationIndicator_ = enabled;
}

void MatrixDisplay::clear() {
    matrix_.clear();
    matrix_.show();
}

void MatrixDisplay::show() {
    matrix_.show();
}

void MatrixDisplay::drawCanvas() {
    
    // A green perimeter communicates AP/configuration mode without stopping
    // the scrolling message beneath it.
    if (configurationIndicator_) {
        const uint16_t green = matrix_.Color(255, 0, 0);
        // I modified this to draw on the canvas
        canvas_.drawRect(0,0,MATRIX_WIDTH, MATRIX_HEIGHT, green);
        // for (uint8_t x = 0; x < MATRIX_WIDTH; ++x) {
//             matrix_.drawPixel(x, 0, green);
//             matrix_.drawPixel(x, MATRIX_HEIGHT - 1, green);
//         }
//         for (uint8_t y = 1; y < MATRIX_HEIGHT - 1; ++y) {
//               matrix_.drawPixel(0, y, green);
//               matrix_.drawPixel(MATRIX_WIDTH - 1, y, green);
//             }
//         }
    }
    
    matrix_.drawRGBBitmap(
        0, 0, canvas_.getBuffer(), MATRIX_WIDTH, MATRIX_HEIGHT);

    
    matrix_.show();
}

Adafruit_NeoMatrix& MatrixDisplay::matrix() {
    return matrix_;
}

GFXcanvas16& MatrixDisplay::canvas() {
    return canvas_;
}
