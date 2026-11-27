#pragma once

#include <Arduino.h>
#include <Wire.h>

struct TouchPoint {
    int16_t x = 0;
    int16_t y = 0;
    bool pressed = false;
};

class TouchController {
public:
    bool Begin();
    TouchPoint Read();

private:
    bool ready_ = false;
    uint8_t ReadRegister(uint8_t reg);
};

