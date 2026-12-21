// Copyright (c) 2026 Lex Talkington @ LexTEngineering - Released under the MIT License
#pragma once

#include <Arduino.h>
#include "../model/BillboardModel.h"
#include "../display/MatrixDisplay.h"

class Billboard {
public:
    Billboard(MatrixDisplay& display, BillboardModel& settings);

    void begin();
    void applySettings();
    void update(uint32_t now);

private:
    void selectFonts();
    void calculateTextWidth();
    void renderCurrentFrame();
    void updateTextColor();
    uint16_t getRandomSkewedColor(uint8_t skew);
    uint16_t colorWheelContained(uint8_t resetCounter);
    uint16_t colorWheelRedOrange(uint8_t saturation);
    uint16_t colorWheelBluePurple(uint8_t saturation);
    uint16_t colorWheelGreenYellow(uint8_t saturation);
    uint16_t parseHexColor(const String& hexColor);

    MatrixDisplay& display_;
    BillboardModel& model_;

    int16_t textX_ = 0;
    uint16_t textWidth_ = 0;
    
    int8_t textY_ = 5;
    
    uint16_t scrollIntervalMs_ = 30;
    uint32_t nextFrameAt_ = 0;
    uint16_t textColor_ = 0;
    uint8_t randomSaturation_ = 127;
};
