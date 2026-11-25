#pragma once

#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>

class MatrixDisplay {
public:
    MatrixDisplay();

    void begin(uint8_t brightness, uint8_t rotation);
    void setBrightness(uint8_t brightness);
    void setBrightnessFromSetting(uint8_t setting);
    void setConfigurationIndicator(bool enabled);
    void setThermalProtection(bool enabled, uint32_t now);
    void clear();
    void show();
    void drawCanvas();

    Adafruit_NeoMatrix& matrix();
    GFXcanvas16& canvas();

private:
    Adafruit_NeoMatrix matrix_;
    GFXcanvas16 canvas_;
    bool configurationIndicator_ = false;
    bool thermalProtection_ = false;
    uint32_t thermalIndicatorStartedAt_ = 0;
};
