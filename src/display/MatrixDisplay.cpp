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

void MatrixDisplay::clear() {
    matrix_.clear();
    matrix_.show();
}

void MatrixDisplay::show() {
    matrix_.show();
}

void MatrixDisplay::drawCanvas() {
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
