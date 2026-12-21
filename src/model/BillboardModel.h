#pragma once

#include <Arduino.h>

struct BillboardModel {
    String message;
    String color;
    uint8_t speed;
    uint8_t brightness;
    uint8_t fontId;
    uint8_t matrixRotation;
    bool autoRotateScreen;

    BillboardModel();

    void setDefaults();
    void sanitize();
};

// Font test glyph string:  !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`abcdefghijklmnopqrstuvwxyz{|}~