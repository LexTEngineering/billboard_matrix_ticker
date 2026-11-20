#pragma once

#include <Arduino.h>

struct BillboardModel {
    String message;
    String color;
    uint8_t speed;
    uint8_t brightness;
    uint8_t fontId;

    BillboardModel();

    void setDefaults();
    void sanitize();
};
