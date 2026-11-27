#include "gps_service.h"

#include "board_config.h"

void GpsService::Begin() {
    serial_.setRxBufferSize(4096);
    serial_.begin(BoardConfig::kGpsBaud, SERIAL_8N1, BoardConfig::kGpsRx, BoardConfig::kGpsTx);
}

void GpsService::Poll() {
    while (serial_.available())
        gps_.encode(serial_.read());
}

GpsSnapshot GpsService::Snapshot() {
    GpsSnapshot out;
    out.location_valid = gps_.location.isValid() && gps_.location.age() < 5000;
    out.time_valid = gps_.time.isValid();
    if (gps_.location.isValid()) {
        out.latitude = gps_.location.lat();
        out.longitude = gps_.location.lng();
        out.age_ms = gps_.location.age();
    }
    if (gps_.speed.isValid())
        out.speed_kmh = gps_.speed.kmph();
    if (gps_.course.isValid())
        out.course_deg = gps_.course.deg();
    if (gps_.altitude.isValid())
        out.altitude_m = gps_.altitude.meters();
    if (gps_.hdop.isValid())
        out.hdop = gps_.hdop.hdop();
    if (gps_.satellites.isValid())
        out.satellites = gps_.satellites.value();
    if (out.time_valid) {
        out.hour = gps_.time.hour();
        out.minute = gps_.time.minute();
    }
    out.chars_processed = gps_.charsProcessed();
    return out;
}

