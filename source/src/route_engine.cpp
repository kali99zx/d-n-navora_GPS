#include "route_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "vietnamese_text.h"

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kEarthRadiusM = 6371000.0;

String CsvEscape(const String& input) {
    String out = input;
    out.replace(',', ' ');
    out.replace('\n', ' ');
    out.replace('\r', ' ');
    return out;
}
bool ParseCoordinate(String field, double& coordinate) {
    field.trim();
    const char* start = field.c_str();
    char* end = nullptr;
    coordinate = strtod(start, &end);
    return end != start && *end == '\0' && std::isfinite(coordinate);
}
}  // namespace

void RouteEngine::Clear() {
    points_.clear();
    remaining_.clear();
    state_ = {};
    name_ = "Tuyến đường";
}

void RouteEngine::SetName(const String& name) {
    name_ = LimitUtf8(name, 90);
}

bool RouteEngine::AddPoint(double latitude, double longitude, Maneuver maneuver,
                           const String& street, size_t point_limit) {
    if (!isfinite(latitude) || !isfinite(longitude) || latitude < -90 || latitude > 90 ||
        longitude < -180 || longitude > 180 || points_.size() >= point_limit) {
        return false;
    }
    points_.push_back({latitude, longitude, maneuver, LimitUtf8(street, 120)});
    return true;
}

Maneuver RouteEngine::ParseManeuver(const String& value) {
    String text = value;
    text.toLowerCase();
    text.trim();
    if (text == "left" || text == "trai") return Maneuver::kLeft;
    if (text == "right" || text == "phai") return Maneuver::kRight;
    if (text == "slight_left") return Maneuver::kSlightLeft;
    if (text == "slight_right") return Maneuver::kSlightRight;
    if (text == "uturn" || text == "quay_dau") return Maneuver::kUTurn;
    if (text == "arrive" || text == "den_noi") return Maneuver::kArrive;
    if (text == "track") return Maneuver::kTrack;
    return Maneuver::kStraight;
}

const char* RouteEngine::ManeuverName(Maneuver maneuver) {
    switch (maneuver) {
        case Maneuver::kLeft: return "left";
        case Maneuver::kRight: return "right";
        case Maneuver::kSlightLeft: return "slight_left";
        case Maneuver::kSlightRight: return "slight_right";
        case Maneuver::kUTurn: return "uturn";
        case Maneuver::kArrive: return "arrive";
        case Maneuver::kTrack: return "track";
        default: return "straight";
    }
}

bool RouteEngine::Load(fs::FS& fs, const char* path) {
    File file = fs.open(path, FILE_READ);
    if (!file)
        return false;
    if (file.size() > 96 * 1024) return false;
    RouteEngine loaded;
    bool first_line = true;
    while (file.available()) {
        // Fixed buffer: an oversized or malformed row invalidates the whole file.
        char row[192];
        size_t count = 0;
        while (file.available()) {
            const int byte = file.read();
            if (byte < 0 || byte == 0 || count >= sizeof(row) - 1) return false;
            if (byte == '\n') break;
            row[count++] = static_cast<char>(byte);
        }
        row[count] = '\0';
        const bool bom = first_line && count >= 3 && memcmp(row, "\xEF\xBB\xBF", 3) == 0;
        first_line = false;
        String line(row + (bom ? 3 : 0));
        line.trim();
        if (line.isEmpty() || line.startsWith("#")) continue;
        if (line.startsWith("name=")) {
            loaded.SetName(line.substring(5));
            continue;
        }
        const int comma1 = line.indexOf(',');
        if (comma1 < 1) return false;
        const int comma2 = line.indexOf(',', comma1 + 1);
        if (comma2 < 0) return false;
        const int comma3 = line.indexOf(',', comma2 + 1);
        double latitude, longitude;
        if (!ParseCoordinate(line.substring(0, comma1), latitude) ||
            !ParseCoordinate(line.substring(comma1 + 1, comma2), longitude)) return false;
        String turn = comma3 < 0 ? line.substring(comma2 + 1)
                                : line.substring(comma2 + 1, comma3);
        turn.trim();
        turn.toLowerCase();
        const auto maneuver = ParseManeuver(turn);
        if (maneuver == Maneuver::kStraight && turn != "straight") return false;
        const String street = comma3 < 0 ? "" : line.substring(comma3 + 1);
        if (!loaded.AddPoint(latitude, longitude, maneuver, street)) return false;
    }
    if (loaded.Points().size() < 2) return false;
    *this = std::move(loaded);
    Start();
    return true;
}

bool RouteEngine::Save(fs::FS& fs, const char* path) const {
    File file = fs.open(path, FILE_WRITE);
    if (!file)
        return false;
    file.print("name=");
    file.println(CsvEscape(name_));
    for (const auto& point : points_) {
        file.printf("%.7f,%.7f,%s,%s\n", point.latitude, point.longitude,
                    ManeuverName(point.maneuver), CsvEscape(point.street).c_str());
    }
    file.close();
    return true;
}

void RouteEngine::Start() {
    state_ = {};
    state_.active = points_.size() >= 2;
    state_.target_index = points_.size() >= 2 ? 1 : 0;
    remaining_.assign(points_.size(), 0);
    for (size_t i = points_.size(); i > 1; --i) {
        const auto& a = points_[i - 2];
        const auto& b = points_[i - 1];
        remaining_[i - 2] = remaining_[i - 1] +
            DistanceMeters(a.latitude, a.longitude, b.latitude, b.longitude);
    }
}

float RouteEngine::DistanceMeters(double lat1, double lon1, double lat2, double lon2) {
    const double p1 = lat1 * kPi / 180.0;
    const double p2 = lat2 * kPi / 180.0;
    const double dp = (lat2 - lat1) * kPi / 180.0;
    const double dl = (lon2 - lon1) * kPi / 180.0;
    const double a = sin(dp / 2) * sin(dp / 2) + cos(p1) * cos(p2) *
                     sin(dl / 2) * sin(dl / 2);
    return kEarthRadiusM * 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
}

float RouteEngine::BearingDegrees(double lat1, double lon1, double lat2, double lon2) {
    const double p1 = lat1 * kPi / 180.0;
    const double p2 = lat2 * kPi / 180.0;
    const double dl = (lon2 - lon1) * kPi / 180.0;
    const double y = sin(dl) * cos(p2);
    const double x = cos(p1) * sin(p2) - sin(p1) * cos(p2) * cos(dl);
    float degrees = atan2(y, x) * 180.0 / kPi;
    if (degrees < 0) degrees += 360.0f;
    return degrees;
}

float RouteEngine::RemainingDistance(size_t from) const {
    return from < remaining_.size() ? remaining_[from] : 0;
}

void RouteEngine::Update(const GpsSnapshot& gps) {
    if (!state_.active || !gps.location_valid || state_.target_index >= points_.size())
        return;
    auto distance_to = [&](size_t index) {
        return DistanceMeters(gps.latitude, gps.longitude, points_[index].latitude,
                              points_[index].longitude);
    };

    // Use a short local corridor instead of a distance to one sparse waypoint.
    const double lon_scale = cos(gps.latitude * kPi / 180.0) * 111195.0;
    auto d2_to_segment = [&](const RoutePoint& a, const RoutePoint& b) {
        const double ax = (a.longitude - gps.longitude) * lon_scale;
        const double ay = (a.latitude - gps.latitude) * 111195.0;
        const double dx = (b.longitude - a.longitude) * lon_scale;
        const double dy = (b.latitude - a.latitude) * 111195.0;
        const double d2 = dx * dx + dy * dy;
        const double t = d2 > 0 ? std::clamp(-(ax * dx + ay * dy) / d2, 0.0, 1.0) : 0;
        return (ax + dx * t) * (ax + dx * t) + (ay + dy * t) * (ay + dy * t);
    };
    const size_t start = std::max<size_t>(state_.target_index, 1);
    const size_t end = std::min(points_.size(), start + 12);
    state_.off_route = true;
    for (size_t i = start; i < end; ++i) {
        if (d2_to_segment(points_[i - 1], points_[i]) <= 120.0 * 120.0) {
            state_.off_route = false;
            break;
        }
    }
    if (state_.off_route) return;

    // Skip passed route points but never jump over more than six points in one fix.
    for (int i = 0; i < 6 && state_.target_index + 1 < points_.size(); ++i) {
        const float current = distance_to(state_.target_index);
        const float next = distance_to(state_.target_index + 1);
        const Maneuver m = points_[state_.target_index].maneuver;
        const bool is_turn = m != Maneuver::kStraight && m != Maneuver::kTrack;
        if (current < (is_turn ? 9.0f : 18.0f) || next + 12.0f < current)
            ++state_.target_index;
        else
            break;
    }

    const RoutePoint& target = points_[state_.target_index];
    state_.target_distance_m = distance_to(state_.target_index);
    state_.bearing_deg = BearingDegrees(gps.latitude, gps.longitude, target.latitude,
                                        target.longitude);
    state_.remaining_distance_m = state_.target_distance_m + RemainingDistance(state_.target_index);
    size_t cue = state_.target_index;
    const float leg_distance = state_.target_distance_m;
    while (cue + 1 < points_.size() && points_[cue].maneuver == Maneuver::kTrack) ++cue;
    // If there is no turn except arrival, retain the bám tuyến HUD until near the destination.
    const float distance_to_cue = leg_distance + RemainingDistance(state_.target_index) -
                                  RemainingDistance(cue);
    if (cue < points_.size() && distance_to_cue <= 500 && points_[cue].maneuver != Maneuver::kTrack) {
        state_.maneuver = points_[cue].maneuver;
        state_.street = points_[cue].street;
        state_.target_distance_m = distance_to_cue;
    } else {
        state_.maneuver = target.maneuver;
        state_.street = target.street;
    }
    const float estimated_speed = max(gps.speed_kmh, 18.0f);
    state_.eta_minutes = static_cast<int>(ceil(state_.remaining_distance_m / 1000.0f /
                                                estimated_speed * 60.0f));
    if (state_.target_index == points_.size() - 1 && state_.target_distance_m < 15.0f) {
        state_.arrived = true;
        state_.active = false;
        state_.maneuver = Maneuver::kArrive;
    }
}

