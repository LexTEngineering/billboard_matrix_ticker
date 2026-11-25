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

void MatrixDisplay::begin(uint8_t brightness, uint8_t rotation) {
    matrix_.begin();
    matrix_.setRotation(rotation);
    matrix_.setBrightness(brightness);
    matrix_.setTextWrap(false);
    matrix_.clear();
    matrix_.show();
}

void MatrixDisplay::setBrightness(uint8_t brightness) {
    matrix_.setBrightness(thermalProtection_
        ? THERMAL_PROTECTION_BRIGHTNESS
        : brightness);
}

void MatrixDisplay::setBrightnessFromSetting(uint8_t setting) {
    // Keep the model and Preferences value as a user-facing 0-100 percentage.
    // Convert to the conservative hardware brightness range only at the display
    // boundary, so sanitizing or saving settings never changes their meaning.
    const uint8_t boundedSetting = static_cast<uint8_t>(
        constrain(setting, SETTINGS_BRIGHTNESS_MINIMUM, SETTINGS_BRIGHTNESS_LIMIT));
    Serial.printf("Bound brightness: %d\n", boundedSetting); Serial.println("___");
    const uint8_t hardwareBrightness = static_cast<uint8_t>(
        map(boundedSetting,
            SETTINGS_BRIGHTNESS_MINIMUM,
            SETTINGS_BRIGHTNESS_LIMIT,
            MATRIX_BRIGHTNESS_MINIMUM,
            MATRIX_BRIGHTNESS_LIMIT));
    
    Serial.printf("Hardware brightness: %d\n", hardwareBrightness); Serial.println("___");
    setBrightness(hardwareBrightness);
}

void MatrixDisplay::setConfigurationIndicator(bool enabled) {
    configurationIndicator_ = enabled;
}

void MatrixDisplay::setThermalProtection(bool enabled, uint32_t now) {
    if (thermalProtection_ == enabled) {
        return;
    }

    thermalProtection_ = enabled;
    if (enabled) {
        thermalIndicatorStartedAt_ = now;
        matrix_.setBrightness(THERMAL_PROTECTION_BRIGHTNESS);
    } else {
        // App reapplies the user's selected brightness after protection clears.
    }
}

void MatrixDisplay::clear() {
    matrix_.clear();
    matrix_.show();
}

void MatrixDisplay::show() {
    matrix_.show();
}

void MatrixDisplay::drawCanvas() {

    if (thermalProtection_) {
        matrix_.clear();

        const uint32_t phase = static_cast<uint32_t>(
            millis() - thermalIndicatorStartedAt_) % THERMAL_INDICATOR_PERIOD_MS;
        
        if (phase < THERMAL_INDICATOR_ON_TIME_MS) {
            
            canvas_.fillScreen(0x0000);
            const uint16_t dimRed = matrix_.Color(60, 0, 0);
            canvas_.drawPixel(3, 3, dimRed);
            canvas_.drawPixel(4, 3, dimRed);
            canvas_.drawPixel(3, 4, dimRed);
            canvas_.drawPixel(4, 4, dimRed);
            matrix_.drawRGBBitmap( 0, 0, canvas_.getBuffer(), MATRIX_WIDTH, MATRIX_HEIGHT);
        }

        matrix_.show();
        return;
    }

    
    // A green perimeter communicates AP/configuration mode without stopping
    // the scrolling message beneath it.
    if (configurationIndicator_) {
        // I modified this to draw on the canvas instead of the matrix
        uint8_t greenValue = 60;
        if(matrix_.getBrightness() < 13) greenValue = 124;
        
        // canvas_.drawRect(0,0,MATRIX_WIDTH, MATRIX_HEIGHT, matrix_.Color(0, greenValue, 0)); // First try was to draw a box, keep this. 
        
        // canvas_.drawFastVLine(0, 0, 8, matrix_.Color(0, greenValue, 0)); // Next try was to draw two vertical lines on the sides, it just hides too much, keep this. 
        // canvas_.drawFastVLine(7, 0, 8, matrix_.Color(0, greenValue, 0));
        canvas_.drawPixel(0, 0, matrix_.Color(0, greenValue, 0));
        canvas_.drawPixel(0, 7, matrix_.Color(0, greenValue, 0));
        canvas_.drawPixel(7, 0, matrix_.Color(0, greenValue, 0));
        canvas_.drawPixel(7, 7, matrix_.Color(0, greenValue, 0));
        
    }
    
    matrix_.drawRGBBitmap( 0, 0, canvas_.getBuffer(), MATRIX_WIDTH, MATRIX_HEIGHT);

    
    matrix_.show();
}

Adafruit_NeoMatrix& MatrixDisplay::matrix() {
    return matrix_;
}

GFXcanvas16& MatrixDisplay::canvas() {
    return canvas_;
}
