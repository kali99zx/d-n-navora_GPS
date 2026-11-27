#include "navigation_ui.h"

#include <cmath>

#include "board_config.h"
#include "branding.h"
#include "vietnamese_text.h"

namespace {
constexpr int kTabsX = 8, kTabsY = 205, kTabWidth = 76, kTabsHeight = 30;
constexpr const char* kTabLabels[] = {"Dẫn đường", "Bản đồ", "Vệ tinh", "Đèn"};
constexpr int kTabCount = sizeof(kTabLabels) / sizeof(kTabLabels[0]);
static_assert(static_cast<int>(UiPage::kLight) == kTabCount - 1);

struct ButtonBounds {
    int x, y, w, h;
    constexpr bool Contains(int touch_x, int touch_y) const {
        return touch_x >= x && touch_x < x + w && touch_y >= y && touch_y < y + h;
    }
};
constexpr ButtonBounds kLightOn{18, 138, 136, 46};
constexpr ButtonBounds kLightOff{166, 138, 136, 46};
}  // namespace

void DrawRouteSegment(GFXcanvas16& canvas, float x0, float y0, float x1, float y1,
                      uint16_t color) {
    constexpr int left = 16, right = 302, top = 43, bottom = 190;
    const float dx = x1 - x0, dy = y1 - y0;
    float first = 0, last = 1;
    const auto clip = [&](float p, float q) {
        if (p == 0) return q >= 0;
        const float t = q / p;
        if (p < 0) first = max(first, t);
        else last = min(last, t);
        return first <= last;
    };
    if (!clip(-dx, x0 - left) || !clip(dx, right - x0) ||
        !clip(-dy, y0 - top) || !clip(dy, bottom - y0)) return;

    const int ax = lroundf(x0 + dx * first), ay = lroundf(y0 + dy * first);
    const int bx = lroundf(x0 + dx * last), by = lroundf(y0 + dy * last);
    canvas.drawLine(ax, ay, bx, by, color);
    canvas.drawLine(ax + 1, ay, bx + 1, by, color);
}

NavigationUi::NavigationUi()
    : display_(&display_spi_, BoardConfig::kDisplayDc, BoardConfig::kDisplayCs,
               BoardConfig::kDisplayReset),
      canvas_(BoardConfig::kScreenWidth, BoardConfig::kScreenHeight) {}

bool NavigationUi::Begin() {
    pinMode(BoardConfig::kBacklight, OUTPUT);
    analogWrite(BoardConfig::kBacklight, 0);
    display_spi_.begin(BoardConfig::kDisplaySck, BoardConfig::kDisplayMiso,
                       BoardConfig::kDisplayMosi, BoardConfig::kDisplayCs);
    display_.begin(40000000);
    display_.setRotation(1);
    display_.invertDisplay(true);
    display_.fillScreen(kBg);
    analogWrite(BoardConfig::kBacklight, 230);
    return canvas_.getBuffer() != nullptr;
}

void NavigationUi::DrawCentered(const String& text, int16_t x, int16_t y, uint8_t size,
                                uint16_t color, int max_width) {
    DrawVietnamese(canvas_, text.c_str(), x, y, size, color, max_width, true);
}

void NavigationUi::Splash() {
    if (!canvas_.getBuffer()) return;
    canvas_.fillScreen(kBg);
    canvas_.fillRoundRect(104, 48, 112, 112, 28, kPanel);
    canvas_.drawRoundRect(105, 49, 110, 110, 27, kCyan);
    canvas_.fillTriangle(160, 66, 137, 135, 160, 122, kCyan);
    canvas_.fillTriangle(160, 66, 183, 135, 160, 122, kMint);
    DrawCentered(Branding::kDeviceName, 160, 190, 3, kText);
    display_.drawRGBBitmap(0, 0, canvas_.getBuffer(), 320, 240);
}

void NavigationUi::DrawPill(int16_t x, int16_t y, int16_t width, const String& text,
                            uint16_t color) {
    canvas_.fillRoundRect(x, y, width, 18, 9, kPanel2);
    canvas_.fillCircle(x + 10, y + 9, 3, color);
    DrawVietnamese(canvas_, text.c_str(), x + 18, y + 9, 1, kText, width - 21, false);
}

void NavigationUi::DrawHeader(const GpsSnapshot& gps, const BleRouteService& ble,
                              int battery_percent) {
    canvas_.fillRect(0, 0, 320, 30, kBg);
    DrawVietnamese(canvas_, Branding::kDeviceName, 10, 15, 2, kText, 90, false);
    DrawPill(102, 6, 74, gps.location_valid ? "GPS" : "Tìm GPS", gps.location_valid ? kMint : kOrange);
    DrawPill(182, 6, 56, ble.Connected() ? "LINK" : "BLE", ble.Connected() ? kCyan : kMuted);
    canvas_.drawRoundRect(274, 9, 34, 13, 3, kMuted);
    canvas_.fillRect(308, 13, 3, 5, kMuted);
    const int fill = constrain(map(battery_percent, 0, 100, 0, 30), 0, 30);
    canvas_.fillRoundRect(276, 11, fill, 9, 2, battery_percent < 20 ? kRed : kMint);
    DrawCentered(String(battery_percent), 255, 15, 1, kMuted, 32);
}

void NavigationUi::DrawTabs() {
    canvas_.fillRoundRect(kTabsX, kTabsY, kTabCount * kTabWidth, kTabsHeight, 12, kPanel);
    for (int i = 0; i < kTabCount; ++i) {
        const bool selected = static_cast<int>(page_) == i;
        const int x = kTabsX + i * kTabWidth;
        if (selected)
            canvas_.fillRoundRect(x + 2, kTabsY + 4, kTabWidth - 4, kTabsHeight - 8, 9, kPanel2);
        DrawCentered(kTabLabels[i], x + kTabWidth / 2, kTabsY + kTabsHeight / 2,
                     1, selected ? kCyan : kMuted, kTabWidth - 4);
    }
}

String NavigationUi::FormatDistance(float meters) {
    if (meters < 1000)
        return String(static_cast<int>(roundf(meters / 10.0f) * 10)) + " m";
    return String(meters / 1000.0f, meters < 10000 ? 1 : 0) + " km";
}

void NavigationUi::DrawTurnArrow(int16_t cx, int16_t cy, Maneuver maneuver, uint16_t color,
                                 uint8_t scale) {
    const int w = 5 * scale;
    if (maneuver == Maneuver::kArrive) {
        canvas_.drawCircle(cx, cy, 8 * scale, color);
        canvas_.fillCircle(cx, cy, 3 * scale, color);
        return;
    }
    if (maneuver == Maneuver::kUTurn) {
        canvas_.drawCircle(cx, cy - 2 * scale, 9 * scale, color);
        canvas_.fillTriangle(cx - 13 * scale, cy, cx - 5 * scale, cy - 7 * scale,
                             cx - 4 * scale, cy + 5 * scale, color);
        canvas_.fillRect(cx + 7 * scale, cy - 2 * scale, w, 13 * scale, color);
        return;
    }
    const bool left = maneuver == Maneuver::kLeft || maneuver == Maneuver::kSlightLeft;
    const bool right = maneuver == Maneuver::kRight || maneuver == Maneuver::kSlightRight;
    if (!left && !right) {
        canvas_.fillRect(cx - w / 2, cy - 5 * scale, w, 17 * scale, color);
        canvas_.fillTriangle(cx, cy - 16 * scale, cx - 8 * scale, cy - 5 * scale,
                             cx + 8 * scale, cy - 5 * scale, color);
        return;
    }
    const int direction = left ? -1 : 1;
    canvas_.fillRect(cx - w / 2, cy, w, 12 * scale, color);
    const int horizontal_x = min(static_cast<int>(cx), cx + direction * 12 * scale);
    canvas_.fillRect(horizontal_x, cy - w / 2,
                     12 * scale, w, color);
    canvas_.fillTriangle(cx + direction * 19 * scale, cy,
                         cx + direction * 10 * scale, cy - 7 * scale,
                         cx + direction * 10 * scale, cy + 7 * scale, color);
}

void NavigationUi::DrawNavigation(const GpsSnapshot& gps, const RouteEngine& route) {
    const NavigationState& nav = route.State();
    if (!gps.location_valid) {
        canvas_.fillRoundRect(10, 38, 300, 156, 18, kPanel);
        canvas_.drawCircle(160, 93, 30, kPanel2);
        for (int i = 0; i < 8; ++i) {
            const float a = i * PI / 4;
            canvas_.fillCircle(160 + cosf(a) * 28, 93 + sinf(a) * 28, 2,
                               i < 3 ? kCyan : kMuted);
        }
        DrawCentered("Đang tìm vệ tinh", 160, 138, 2, kText);
        DrawCentered(nav.active ? String("Tuyến đã nạp: ") + route.Name()
                                : String("Đặt ăng-ten ở nơi thoáng"), 160, 165, 1, kMuted, 275);
        return;
    }
    if (nav.active && nav.off_route) {
        canvas_.fillRoundRect(10, 38, 300, 156, 18, kPanel);
        DrawCentered("Lệch tuyến", 160, 85, 2, kOrange);
        DrawCentered("Mở Bản đồ để trở lại tuyến", 160, 118, 1, kText);
        DrawCentered("Hoặc chọn lại điểm đến để tính đường", 160, 147, 1, kMuted);
        return;
    }
    if (!nav.active && !nav.arrived) {
        canvas_.fillRoundRect(10, 38, 300, 156, 18, kPanel);
        DrawCentered("Chưa có tuyến đường", 160, 80, 2, kText);
        DrawCentered(offline_map_ && offline_map_->Ready() ? "Chọn điểm đến trong tab Bản đồ"
                     : "Chép /navora/active.csv vào thẻ SD", 160, 108, 1, kMuted);
        canvas_.fillRoundRect(52, 133, 216, 34, 12, kPanel2);
        DrawCentered(String(gps.latitude, 5) + "  " + String(gps.longitude, 5), 160, 150, 1, kCyan);
        return;
    }

    canvas_.fillRoundRect(10, 38, 108, 156, 18, kPanel);
    if (nav.maneuver == Maneuver::kTrack) {
        canvas_.drawCircle(64, 95, 18, kCyan);
        canvas_.fillCircle(64, 95, 5, kCyan);
    } else {
        DrawTurnArrow(64, 95, nav.maneuver, nav.arrived ? kMint : kCyan, 2);
    }
    DrawCentered(nav.arrived ? String("Đã đến") : FormatDistance(nav.target_distance_m),
                 64, 158, 2, nav.arrived ? kMint : kText, 96);

    canvas_.fillRoundRect(126, 38, 184, 92, 18, kPanel);
    const bool is_track = nav.maneuver == Maneuver::kTrack;
    DrawVietnamese(canvas_, is_track ? "BÁM TUYẾN" : "TIẾP THEO",
                   140, 55, 1, kMuted, 156, false);
    const String street = nav.street.isEmpty() ? route.Name() : nav.street;
    DrawVietnamese(canvas_, street.c_str(), 140, 81, 2, kText, 156, false);
    char bearing[32];
    snprintf(bearing, sizeof(bearing), "Hướng %03d°", static_cast<int>(nav.bearing_deg));
    DrawVietnamese(canvas_, bearing, 140, 109, 1, kMuted, 156, false);

    canvas_.fillRoundRect(126, 138, 88, 56, 15, kPanel);
    DrawCentered(FormatDistance(nav.remaining_distance_m), 170, 159, 2, kText, 80);
    DrawCentered("Còn lại", 170, 183, 1, kMuted);
    canvas_.fillRoundRect(222, 138, 88, 56, 15, kPanel);
    DrawCentered(String(nav.eta_minutes) + " phút", 266, 159, 2, kOrange, 80);
    DrawCentered("Dự kiến", 266, 183, 1, kMuted);
}

void NavigationUi::DrawMap(const GpsSnapshot& gps, const RouteEngine& route) {
    if (offline_map_ && offline_map_->Ready()) {
        DrawOfflineMap(gps, route);
        return;
    }
    canvas_.fillRoundRect(8, 35, 304, 164, 16, kPanel);
    for (int x = 18; x < 312; x += 30)
        canvas_.drawFastVLine(x, 43, 148, kPanel2);
    for (int y = 43; y < 199; y += 30)
        canvas_.drawFastHLine(16, y, 288, kPanel2);
    if (offline_map_ && !offline_map_->Ready())
        DrawCentered(offline_map_->Error(), 160, 177, 1, kMuted);
    if (!gps.location_valid) {
        DrawCentered("Đang chờ vị trí GPS", 160, 116, 2, kMuted);
        return;
    }

    const auto& points = route.Points();
    const float heading = gps.speed_kmh > 3 ? gps.course_deg : 0;
    const float rotation = heading * PI / 180.0f;
    const float meters_per_pixel = max(1.5f, min(8.0f, gps.speed_kmh / 8.0f + 1.5f));
    const double lon_scale = cos(gps.latitude * PI / 180.0) * 111320.0;
    const double lat_scale = 110540.0;
    const float cos_rotation = cosf(rotation), sin_rotation = sinf(rotation);
    float previous_x = 0, previous_y = 0;
    for (size_t i = 0; i < points.size(); ++i) {
        const float east = (points[i].longitude - gps.longitude) * lon_scale;
        const float north = (points[i].latitude - gps.latitude) * lat_scale;
        const float rx = east * cos_rotation - north * sin_rotation;
        const float ry = east * sin_rotation + north * cos_rotation;
        const float x = 160 + rx / meters_per_pixel;
        const float y = 125 - ry / meters_per_pixel;
        if (i != 0)
            DrawRouteSegment(canvas_, previous_x, previous_y, x, y, kCyan);
        previous_x = x;
        previous_y = y;
    }
    canvas_.fillTriangle(160, 104, 151, 137, 160, 132, kText);
    canvas_.fillTriangle(160, 104, 169, 137, 160, 132, kCyan);
    DrawPill(18, 45, 73, String(static_cast<int>(gps.speed_kmh)) + " km/h", kMint);
    DrawPill(225, 45, 68, String(static_cast<int>(heading)) + "°", kOrange);
}

void NavigationUi::DrawGps(const GpsSnapshot& gps, bool sd_ready) {
    canvas_.fillRoundRect(8, 35, 304, 164, 16, kPanel);
    DrawVietnamese(canvas_, "VỆ TINH ĐANG DÙNG", 20, 52, 1, kMuted, 212, false);
    const int bars = min(static_cast<int>(gps.satellites), 12);
    for (int i = 0; i < 12; ++i) {
        const int h = 8 + (i % 4) * 6;
        canvas_.fillRoundRect(20 + i * 16, 92 - h, 10, h, 3,
                              i < bars ? (i < 4 ? kOrange : kMint) : kPanel2);
    }
    DrawCentered(String(gps.satellites), 254, 72, 3, gps.location_valid ? kMint : kOrange);
    DrawCentered("VT", 290, 77, 1, kMuted);

    const String labels[] = {"HDOP", "Độ cao", "Tốc độ", "Thẻ SD"};
    const String values[] = {String(gps.hdop, 1), String(gps.altitude_m, 0) + " m",
                             String(gps.speed_kmh, 1), sd_ready ? "Sẵn sàng" : "Chưa có"};
    for (int i = 0; i < 4; ++i) {
        const int x = 16 + i * 74;
        canvas_.fillRoundRect(x, 108, 68, 68, 12, kPanel2);
        DrawCentered(labels[i], x + 34, 126, 1, kMuted);
        DrawCentered(values[i], x + 34, 151, 1, i == 3 ? (sd_ready ? kMint : kRed) : kText, 64);
    }
    char uart[64];
    snprintf(uart, sizeof(uart), "NMEA %lu B · RX14/TX21",
             static_cast<unsigned long>(gps.chars_processed));
    DrawVietnamese(canvas_, uart, 20, 187, 1, kMuted, 191, false);
    DrawVietnamese(canvas_, Branding::kDeviceName, 230, 187, 1, kCyan, 71, false);
}

void NavigationUi::DrawLight(const LightRelay& light_relay) {
    const bool ready = light_relay.Ready();
    const bool on = light_relay.On();
    const bool fault = !ready || light_write_failed_;
    const uint16_t status_color = fault ? kRed : (on ? kMint : kMuted);
    canvas_.fillRoundRect(8, 35, 304, 164, 16, kPanel);
    DrawVietnamese(canvas_, "ĐÈN NGOÀI", 20, 54, 1, kMuted, 254, false);

    canvas_.fillRoundRect(18, 70, 284, 53, 12, kPanel2);
    canvas_.fillCircle(43, 96, 13, kPanel);
    canvas_.drawCircle(43, 96, 8, status_color);
    if (on && !fault) canvas_.fillCircle(43, 96, 5, status_color);
    const char* status = !ready ? "Lỗi GPIO" : (fault ? "Không đổi được" : (on ? "Đang bật" : "Đang tắt"));
    DrawVietnamese(canvas_, status, 65, 96, 2, fault ? kRed : kText, 176, false);
    DrawPill(244, 87, 48, "IO2", status_color);

    const auto draw_button = [&](const ButtonBounds& bounds, const char* label, bool active, uint16_t accent) {
        canvas_.fillRoundRect(bounds.x, bounds.y, bounds.w, bounds.h, 10, kPanel2);
        if (active) canvas_.drawRoundRect(bounds.x, bounds.y, bounds.w, bounds.h, 10, accent);
        DrawCentered(label, bounds.x + bounds.w / 2, bounds.y + bounds.h / 2, 2,
                     !ready ? kMuted : (active ? accent : kText), bounds.w - 14);
    };
    draw_button(kLightOn, "Bật đèn", ready && on, kMint);
    draw_button(kLightOff, "Tắt đèn", ready && !on, kOrange);
}

void NavigationUi::HandleTouch(int16_t x, int16_t y, int16_t dx, int16_t dy,
                               const GpsSnapshot& gps, LightRelay& light_relay) {
    const bool tapped = abs(dx) + abs(dy) <= 10;
    if (y < 202) {
        if (page_ == UiPage::kMap && offline_map_ && offline_map_->Ready()) {
            HandleMapTouch(x, y, dx, dy, gps);
        } else if (page_ == UiPage::kLight && tapped && light_relay.Ready()) {
            if (kLightOn.Contains(x, y) && kLightOn.Contains(x + dx, y + dy))
                light_write_failed_ = !light_relay.Set(true);
            else if (kLightOff.Contains(x, y) && kLightOff.Contains(x + dx, y + dy))
                light_write_failed_ = !light_relay.Set(false);
        }
        return;
    }
    if (tapped && y >= kTabsY && y < kTabsY + kTabsHeight &&
        x >= kTabsX && x < kTabsX + kTabCount * kTabWidth)
        page_ = static_cast<UiPage>((x - kTabsX) / kTabWidth);
}

void NavigationUi::Render(const GpsSnapshot& gps, const RouteEngine& route,
                          const BleRouteService& ble, const LightRelay& light_relay,
                          bool sd_ready, int battery_percent) {
    if (!canvas_.getBuffer()) return;
    canvas_.fillScreen(kBg);
    DrawHeader(gps, ble, battery_percent);
    switch (page_) {
        case UiPage::kMap: DrawMap(gps, route); break;
        case UiPage::kGps: DrawGps(gps, sd_ready); break;
        case UiPage::kLight: DrawLight(light_relay); break;
        case UiPage::kNavigation: DrawNavigation(gps, route); break;
    }
    DrawTabs();
    display_.drawRGBBitmap(0, 0, canvas_.getBuffer(), 320, 240);
}

