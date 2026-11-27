#include "touch_controller.h"

#include "board_config.h"

bool TouchController::Begin() {
    pinMode(BoardConfig::kTouchReset, OUTPUT);
    digitalWrite(BoardConfig::kTouchReset, LOW);
    delay(12);
    digitalWrite(BoardConfig::kTouchReset, HIGH);
    delay(220);
    pinMode(BoardConfig::kTouchInterrupt, INPUT_PULLUP);
    Wire.begin(BoardConfig::kTouchSda, BoardConfig::kTouchScl, 400000);

    Wire.beginTransmission(BoardConfig::kTouchAddress);
    ready_ = Wire.endTransmission() == 0;
    return ready_;
}

uint8_t TouchController::ReadRegister(uint8_t reg) {
    Wire.beginTransmission(BoardConfig::kTouchAddress);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0)
        return 0;
    if (Wire.requestFrom(BoardConfig::kTouchAddress, static_cast<uint8_t>(1)) != 1)
        return 0;
    return Wire.read();
}

TouchPoint TouchController::Read() {
    TouchPoint point;
    if (!ready_ || ReadRegister(0x02) == 0)
        return point;

    Wire.beginTransmission(BoardConfig::kTouchAddress);
    Wire.write(0x03);
    if (Wire.endTransmission(false) != 0 ||
        Wire.requestFrom(BoardConfig::kTouchAddress, static_cast<uint8_t>(4)) != 4) {
        return point;
    }
    const uint8_t xh = Wire.read();
    const uint8_t xl = Wire.read();
    const uint8_t yh = Wire.read();
    const uint8_t yl = Wire.read();
    const int16_t raw_x = ((xh & 0x0F) << 8) | xl;
    const int16_t raw_y = ((yh & 0x0F) << 8) | yl;

    // FT6336 reports portrait coordinates; display rotation is landscape (1).
    point.x = constrain(raw_y, 0, BoardConfig::kScreenWidth - 1);
    point.y = constrain(239 - raw_x, 0, BoardConfig::kScreenHeight - 1);
    point.pressed = true;
    return point;
}

