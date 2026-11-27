#pragma once

#include <Arduino.h>

namespace BoardConfig {
constexpr int kDisplaySck = 12;
constexpr int kDisplayMosi = 11;
constexpr int kDisplayMiso = 13;
constexpr int kDisplayCs = 10;
constexpr int kDisplayDc = 46;
constexpr int kDisplayReset = -1;
constexpr int kBacklight = 45;

constexpr int kTouchSda = 16;
constexpr int kTouchScl = 15;
constexpr int kTouchReset = 18;
constexpr int kTouchInterrupt = 17;
constexpr uint8_t kTouchAddress = 0x38;

constexpr int kSdClock = 38;
constexpr int kSdCommand = 40;
constexpr int kSdData0 = 39;

// GPS TX -> GPIO14. GPS RX <- GPIO21.
constexpr int kGpsRx = 14;
constexpr int kGpsTx = 21;
constexpr uint32_t kGpsBaud = 9600;

// IO2 on the expansion header, alongside IO14 and IO21.
constexpr int kLightRelay = 2;
constexpr bool kLightRelayActiveLow = true;
static_assert(kLightRelay != kGpsRx && kLightRelay != kGpsTx);

constexpr int kBatteryAdc = 9;
constexpr int kBootButton = 0;
constexpr int kRgbLed = 42;
constexpr int kScreenWidth = 320;
constexpr int kScreenHeight = 240;
}  // namespace BoardConfig

