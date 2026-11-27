#pragma once

#include <Arduino.h>
#include <TinyGPSPlus.h>

struct GpsSnapshot {
    bool location_valid = false;
    bool time_valid = false;
    double latitude = 0;
    double longitude = 0;
    float speed_kmh = 0;
    float course_deg = 0;
    float altitude_m = 0;
    float hdop = 99.9f;
    uint32_t satellites = 0;
    uint32_t age_ms = UINT32_MAX;
    uint32_t chars_processed = 0;
    uint8_t hour = 0;
    uint8_t minute = 0;
};

class GpsService {
public:
    void Begin();
    void Poll();
    GpsSnapshot Snapshot();

private:
    HardwareSerial serial_{1};
    TinyGPSPlus gps_;
};

