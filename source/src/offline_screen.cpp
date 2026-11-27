#include "navigation_ui.h"

#include <algorithm>
#include <cmath>
#include <numeric>

#include "vietnamese_text.h"

void DrawRouteSegment(GFXcanvas16&, float, float, float, float, uint16_t);

namespace {
constexpr int kCx = 160, kCy = 121;
constexpr size_t kRows = 5;
constexpr float kZoom[] = {300, 45, 15, 5, 2};
constexpr uint16_t kInk[] = {0x1B1C, 0x2389, 0x3990, 0x52F2, 0x6B96,
                             0xA4B4, 0xE5B0, 0xF6D1, 0xB3D7};
constexpr uint16_t kMapBg = 0x18E6;

float D2(Offline::Point a, Offline::Point b) {
    const float x = a.x - b.x, y = a.y - b.y;
    return x * x + y * y;
}

Offline::Point XY(const Offline::Place& p) {
    return {static_cast<float>(p.x), static_cast<float>(p.y)};
}

String Distance(float m) {
    return m < 1000 ? String(static_cast<int>(m)) + " m" : String(m / 1000, 1) + " km";
}
}  // namespace

void NavigationUi::SetOfflineMap(const Offline::Map& map) {
    offline_map_ = &map;
    if (map.Ready()) page_ = UiPage::kMap;
}

Offline::Point NavigationUi::MapCenter(const GpsSnapshot& gps) const {
    if (follow_gps_ && gps.location_valid) {
        const auto p = offline_map_->Project(gps.latitude, gps.longitude);
        if (offline_map_->Contains(p)) return p;
    }
    return map_center_;
}

float NavigationUi::MapScale() const { return kZoom[zoom_]; }

void NavigationUi::MapButton(int x, int y, int w, const char* label, uint16_t text) {
    canvas_.fillRoundRect(x, y, w, 24, 7, kPanel2);
    DrawVietnamese(canvas_, label, x + w / 2, y + 12, 1, text ? text : kText, w - 6, true);
}

void NavigationUi::OpenPlaces(const GpsSnapshot& gps) {
    show_places_ = true;
    place_page_ = 0;
    place_order_.clear();
    const auto& places = offline_map_->Places();
    const auto center = MapCenter(gps);
    for (uint16_t i = 0; i < places.size(); ++i)
        if (place_filter_ == 7 || places[i].type == place_filter_) place_order_.push_back(i);
    std::sort(place_order_.begin(), place_order_.end(), [&](uint16_t a, uint16_t b) {
        const float da = D2(center, XY(places[a])), db = D2(center, XY(places[b]));
        return da == db ? a < b : da < db;
    });
}

void NavigationUi::DrawPlaces() {
    canvas_.fillRoundRect(8, 32, 304, 171, 12, kPanel);
    const String filter = String("Loại: ") + Offline::Map::Category(place_filter_);
    MapButton(12, 34, 158, filter.c_str(), kCyan);
    MapButton(232, 34, 74, "Đóng");
    if (place_order_.empty()) DrawCentered("Không có địa điểm loại này", 160, 103, 1, kMuted);
    const auto& places = offline_map_->Places();
    for (size_t i = 0; i < kRows; ++i) {
        const size_t pos = place_page_ * kRows + i;
        if (pos >= place_order_.size()) break;
        const auto& p = places[place_order_[pos]];
        const int y = 61 + i * 22;
        canvas_.fillRoundRect(13, y, 294, 20, 4, kPanel2);
        canvas_.fillCircle(21, y + 10, 3, p.type == 0 ? kCyan : kOrange);
        DrawVietnamese(canvas_, p.name, 30, y + 10, 1, kText, 270, false);
    }
    if (place_page_ > 0) MapButton(13, 173, 91, "Trước");
    if ((place_page_ + 1) * kRows < place_order_.size()) MapButton(216, 173, 91, "Sau");
    const size_t pages = (place_order_.size() + kRows - 1) / kRows;
    DrawCentered(String(pages ? place_page_ + 1 : 0) + "/" + String(pages), 160, 185, 1, kMuted);
}

void NavigationUi::DrawOfflineMap(const GpsSnapshot& gps, const RouteEngine& route) {
    if (show_places_) {
        DrawPlaces();
        return;
    }

    canvas_.fillRoundRect(8, 32, 304, 171, 12, kMapBg);
    const auto center = MapCenter(gps);
    const float scale = MapScale();
    const float left = center.x - 145 * scale, right = center.x + 145 * scale;
    const float bottom = center.y - 80 * scale, top = center.y + 80 * scale;
    const auto px = [&](float x) { return kCx + (x - center.x) / scale; };
    const auto py = [&](float y) { return kCy - (y - center.y) / scale; };
    const auto draw = [&](float ax, float ay, float bx, float by, uint16_t ink) {
        if ((ax < left && bx < left) || (ax > right && bx > right) ||
            (ay < bottom && by < bottom) || (ay > top && by > top)) return;
        DrawRouteSegment(canvas_, px(ax), py(ay), px(bx), py(by), ink);
    };
    for (const auto& s : offline_map_->Segments()) {
        if (s.style > 1 && s.style < (zoom_ == 0 ? 6 : zoom_ == 1 ? 4 : zoom_ == 2 ? 3 : 2)) continue;
        if (zoom_ < 2 && s.style == 1) continue;
        draw(s.ax, s.ay, s.bx, s.by, kInk[s.style]);
    }

    const float r = offline_map_->Radius();
    for (int i = 0; i < 72; ++i) {
        const float a = (2 * PI / 72) * i, b = a + 2 * PI / 72;
        draw(cosf(a) * r, sinf(a) * r, cosf(b) * r, sinf(b) * r, kMuted);
    }

    int labels = 0;
    int occupied_x[10]{}, occupied_y[10]{};
    for (const auto& place : offline_map_->Places()) {
        if (place.type != 0 && zoom_ < 3) continue;
        const int x = px(place.x), y = py(place.y);
        if (x < 23 || x > 295 || y < 65 || y > 164) continue;
        canvas_.fillCircle(x, y, 2, place.type == 0 ? kText : kMuted);
        if (labels >= 10 || (place.type != 0 && zoom_ < 4)) continue;
        bool overlap = false;
        for (int j = 0; j < labels; ++j)
            if (abs(x - occupied_x[j]) < 91 && abs(y - occupied_y[j]) < 15) overlap = true;
        if (overlap || x > 225) continue;
        occupied_x[labels] = x;
        occupied_y[labels++] = y;
        DrawVietnamese(canvas_, place.name, x + 4, y - 5, 1, kText, 78, false);
    }

    // At close zooms show OSM road labels without forcing text onto every short segment.
    if (zoom_ >= 3 && labels < 10) {
        uint16_t shown[4]{};
        int shown_count = 0;
        const auto& roads = offline_map_->Roads();
        for (uint32_t i = 0; i < roads.nodes.size() && labels < 10 && shown_count < 4; ++i) {
            const auto& n = roads.nodes[i];
            if (n.x < left || n.x > right || n.y < bottom || n.y > top) continue;
            for (uint32_t ei = roads.Begin(i); ei < roads.End(i); ++ei) {
                const auto& e = roads.arcs[ei];
                if (!e.street || !*offline_map_->StreetName(e.street) ||
                    std::find(shown, shown + shown_count, e.street) != shown + shown_count) continue;
                const auto& v = roads.nodes[e.destination];
                const int x = px((n.x + v.x) * .5f), y = py((n.y + v.y) * .5f);
                if (x < 22 || x > 207 || y < 65 || y > 151) continue;
                bool overlap = false;
                for (int j = 0; j < labels; ++j)
                    if (abs(x - occupied_x[j]) < 104 && abs(y - occupied_y[j]) < 17) overlap = true;
                if (overlap) continue;
                shown[shown_count++] = e.street;
                occupied_x[labels] = x;
                occupied_y[labels++] = y;
                DrawVietnamese(canvas_, offline_map_->StreetName(e.street), x + 3, y - 6,
                               1, kText, 94, false);
                break;
            }
        }
    }

    Offline::Point prev{};
    bool has_prev = false;
    for (const auto& p : route.Points()) {
        const auto here = offline_map_->Project(p.latitude, p.longitude);
        if (has_prev) draw(prev.x, prev.y, here.x, here.y, kCyan);
        prev = here;
        has_prev = true;
    }

    if (gps.location_valid) {
        const auto fix = offline_map_->Project(gps.latitude, gps.longitude);
        const int x = px(fix.x), y = py(fix.y);
        if (x > 17 && x < 303 && y > 48 && y < 186) {
            const float heading = gps.course_deg * PI / 180.0f;
            const float dx = sinf(heading), dy = -cosf(heading);
            if (gps.speed_kmh > 4)
                canvas_.fillTriangle(x + 11 * dx, y + 11 * dy, x - 5 * dx + 5 * dy,
                                     y - 5 * dy - 5 * dx, x - 5 * dx - 5 * dy,
                                     y - 5 * dy + 5 * dx, kMint);
            else {
                canvas_.drawCircle(x, y, 7, kText);
                canvas_.fillCircle(x, y, 4, kMint);
            }
        }
    }
    if (has_pick_) {
        const int x = px(picked_.x), y = py(picked_.y);
        if (x > 21 && x < 299 && y > 51 && y < 190) {
            canvas_.drawCircle(x, y, 6, kOrange);
            canvas_.drawFastHLine(x - 9, y, 19, kOrange);
            canvas_.drawFastVLine(x, y - 9, 19, kOrange);
        }
    }

    MapButton(12, 35, 92, "Địa điểm", kCyan);
    MapButton(110, 35, 72, "Về GPS", kMint);
    MapButton(246, 35, 27, "-");
    MapButton(279, 35, 27, "+");

    if (has_pick_ || !map_status_.isEmpty()) {
        canvas_.fillRoundRect(12, 153, 295, 30, 7, kPanel);
        if (has_pick_) {
            DrawVietnamese(canvas_, picked_name_.c_str(), 19, 161, 1, kText, 185, false);
            const String hint = !map_status_.isEmpty() ? map_status_ :
                gps.location_valid ? Distance(sqrtf(D2(picked_, offline_map_->Project(gps.latitude, gps.longitude)))) + " đường chim bay"
                                   : String("Đang chờ GPS");
            DrawVietnamese(canvas_, hint.c_str(), 19, 175, 1, kMuted, 185, false);
            MapButton(211, 156, 91, "Chỉ đường", kMint);
        } else {
            DrawCentered(map_status_, 160, 168, 1, kMuted, 280);
        }
    }
    canvas_.fillRect(12, 185, 296, 14, kPanel);
    DrawVietnamese(canvas_, "© OpenStreetMap contributors", 18, 192, 1, kMuted, 203, false);
    const bool outside = gps.location_valid && !offline_map_->Contains(offline_map_->Project(gps.latitude, gps.longitude));
    DrawVietnamese(canvas_, outside ? "Ngoài vùng" : "Offline", 235, 192, 1, outside ? kOrange : kMint, 66, false);
}

void NavigationUi::HandleMapTouch(int16_t x, int16_t y, int16_t dx, int16_t dy,
                                  const GpsSnapshot& gps) {
    if (route_request_) return;
    const auto center = MapCenter(gps);
    if (abs(dx) + abs(dy) > 10) {
        if (show_places_ || y < 61 || y > 181) return;
        const float limit = offline_map_->Radius();
        const float scale = MapScale();
        follow_gps_ = false;
        map_center_ = {std::clamp(center.x - dx * scale, -limit, limit),
                       std::clamp(center.y + dy * scale, -limit, limit)};
        return;
    }
    if (show_places_) {
        if (y >= 33 && y <= 58) {
            if (x < 175) {
                place_filter_ = (place_filter_ + 1) % 8;
                OpenPlaces(gps);
            } else if (x > 227) show_places_ = false;
        } else if (y >= 61 && y < 171) {
            const size_t item = place_page_ * kRows + (y - 61) / 22;
            if (item >= place_order_.size()) return;
            const auto& p = offline_map_->Places()[place_order_[item]];
            map_center_ = picked_ = XY(p);
            picked_name_ = p.name;
            has_pick_ = true;
            show_places_ = follow_gps_ = false;
            if (zoom_ < 2) zoom_ = 2;
            map_status_ = "";
        } else if (y >= 173 && y <= 200) {
            if (x < 106 && place_page_) --place_page_;
            if (x > 215 && (place_page_ + 1) * kRows < place_order_.size()) ++place_page_;
        }
        return;
    }
    if (y >= 34 && y <= 59) {
        if (x < 105) OpenPlaces(gps);
        else if (x < 184) {
            follow_gps_ = true;
            has_pick_ = false;
            map_center_ = {};
            map_status_ = "";
        } else if (x >= 246 && x < 276 && zoom_ > 0) --zoom_;
        else if (x >= 279 && zoom_ + 1 < sizeof(kZoom) / sizeof(kZoom[0])) ++zoom_;
        return;
    }
    if (has_pick_ && y >= 153 && y <= 183 && x >= 209) {
        if (!gps.location_valid) map_status_ = "Chờ GPS để tính tuyến";
        else {
            route_request_ = true;
            map_status_ = "Đang tính tuyến...";
        }
        return;
    }
    if (y < 61 || y > 183 || x < 16 || x > 304) return;
    Offline::Point selection{center.x + (x - kCx) * MapScale(),
                             center.y - (y - kCy) * MapScale()};
    if (!offline_map_->Contains(selection)) {
        has_pick_ = false;
        map_status_ = "Điểm nằm ngoài vùng 20 km";
        return;
    }
    follow_gps_ = false;
    map_center_ = selection;
    picked_ = selection;
    picked_name_ = "Điểm trên bản đồ";
    has_pick_ = true;
    map_status_ = "";
}

void NavigationUi::ProcessRouteRequest(const GpsSnapshot& gps, RouteEngine& route) {
    if (!route_request_) return;
    route_request_ = false;
    if (!gps.location_valid) {
        map_status_ = "Chờ GPS để tính tuyến";
        return;
    }
    if (offline_map_->BuildRoute(offline_map_->Project(gps.latitude, gps.longitude), picked_,
                                 picked_name_, route, map_status_)) {
        has_pick_ = false;
        follow_gps_ = true;
        page_ = UiPage::kNavigation;
        route.Update(gps);
    }
}
