#include "offline_map.h"

#include <Arduino.h>

#include <cmath>
#include <cstring>
#include <utility>

#include "route_engine.h"

namespace Offline {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kMetersPerDegree = 6371000.0 * kPi / 180.0;
struct Header {
    char magic[4];
    uint32_t version;
    int32_t lat_e7, lon_e7;
    uint32_t radius, segments, places, nodes, arcs, names, turns;
};
static_assert(sizeof(Header) == 44);

template<class T>
bool LoadArray(File& file, Array<T>& arr, size_t count) {
    arr.resize(count);
    auto* ptr = reinterpret_cast<uint8_t*>(arr.data());
    size_t bytes = count * sizeof(T);
    while (bytes) {
        const size_t requested = min(bytes, static_cast<size_t>(8192));
        if (file.read(ptr, requested) != requested) return false;
        bytes -= requested;
        ptr += requested;
        delay(1);
    }
    return true;
}

bool Terminated(const char* label, size_t s) { return memchr(label, 0, s) != nullptr; }

Maneuver TurnAt(Point a, Point p, Point b, bool junction) {
    const double dx = p.x - a.x, dy = p.y - a.y;
    const double ox = b.x - p.x, oy = b.y - p.y;
    if ((dx * dx + dy * dy) < 4 || (ox * ox + oy * oy) < 4) return Maneuver::kTrack;
    const double angle = atan2(dx * oy - dy * ox, dx * ox + dy * oy) * 180.0 / kPi;
    const double mag = std::abs(angle);
    if (mag >= 165) return Maneuver::kUTurn;
    if (!junction) return Maneuver::kTrack;
    if (mag >= 45) return angle > 0 ? Maneuver::kLeft : Maneuver::kRight;
    if (mag >= 25) return angle > 0 ? Maneuver::kSlightLeft : Maneuver::kSlightRight;
    return Maneuver::kTrack;
}
}  // namespace

bool Map::Load(fs::FS& fs) {
    File file = fs.open(kPath, FILE_READ);
    if (!file) {
        error_ = "Thiếu file bản đồ trên thẻ";
        return false;
    }
    error_ = "File bản đồ không hợp lệ";
    Header h{};
    if (file.read(reinterpret_cast<uint8_t*>(&h), sizeof(h)) != sizeof(h) ||
        memcmp(h.magic, "NVM1", 4) != 0 || h.version != 1 ||
        h.lat_e7 < -850000000 || h.lat_e7 > 850000000 ||
        h.lon_e7 < -1800000000 || h.lon_e7 > 1800000000 ||
        h.radius == 0 || h.radius > 30000 || h.segments == 0 || h.segments > 210000 ||
        h.places > 4096 || h.nodes < 2 || h.nodes > 125000 || h.arcs == 0 ||
        h.arcs > 260000 || h.names == 0 || h.names > 4400 || h.turns > 24000)
        return false;
    const size_t expected = sizeof(h) + sizeof(Segment) * h.segments +
        sizeof(Place) * h.places + sizeof(Node) * h.nodes + sizeof(Arc) * h.arcs +
        sizeof(Street) * h.names + sizeof(Turn) * h.turns;
    if (file.size() != expected) return false;

    Graph graph;
    Array<Segment> segments;
    Array<Place> places;
    Array<Street> names;
    try {
        if (!LoadArray(file, segments, h.segments) || !LoadArray(file, places, h.places) ||
            !LoadArray(file, graph.nodes, h.nodes) || !LoadArray(file, graph.arcs, h.arcs) ||
            !LoadArray(file, names, h.names) || !LoadArray(file, graph.forbidden, h.turns)) return false;
    } catch (const std::bad_alloc&) {
        error_ = "Không đủ PSRAM cho bản đồ";
        return false;
    }
    const auto valid = [&](int16_t x, int16_t y) {
        return int64_t(x) * x + int64_t(y) * y <= int64_t(h.radius) * h.radius;
    };
    for (const auto& s : segments)
        if (s.style > 8 || !valid(s.ax, s.ay) || !valid(s.bx, s.by)) return false;
    for (const auto& p : places)
        if (p.type > 6 || !Terminated(p.name, sizeof(p.name)) || !valid(p.x, p.y)) return false;
    for (const auto& n : graph.nodes)
        if (!valid(n.x, n.y)) return false;
    for (const auto& n : names)
        if (!Terminated(n.name, sizeof(n.name))) return false;
    if (!graph.Valid(h.names)) return false;
    segments_ = std::move(segments);
    places_ = std::move(places);
    names_ = std::move(names);
    graph_ = std::move(graph);
    latitude_ = h.lat_e7 / 1e7;
    longitude_ = h.lon_e7 / 1e7;
    lon_scale_ = kMetersPerDegree * cos(latitude_ * kPi / 180.0);
    radius_m_ = h.radius;
    error_ = "";
    return true;
}

Point Map::Project(double lat, double lon) const {
    return {static_cast<float>((lon - longitude_) * lon_scale_),
            static_cast<float>((lat - latitude_) * kMetersPerDegree)};
}

bool Map::Contains(Point point) const {
    return Ready() && point.x * point.x + point.y * point.y <= float(radius_m_) * radius_m_;
}

const char* Map::Category(uint8_t category) {
    constexpr const char* labels[] = {"Khu dân cư", "Nhiên liệu", "Y tế", "Ăn uống",
                                      "Du lịch", "Trường học", "Khác"};
    return category < sizeof(labels) / sizeof(labels[0]) ? labels[category] : "Tất cả";
}

void Map::Append(RouteEngine& route, Point p, uint8_t maneuver, const String& name) const {
    route.AddPoint(latitude_ + p.y / kMetersPerDegree, longitude_ + p.x / lon_scale_,
                   static_cast<Maneuver>(maneuver), name, 8192);
}

bool Map::BuildRoute(Point from, Point to, const String& name, RouteEngine& route,
                     String& status) const {
    if (!Contains(from) || !Contains(to)) {
        status = "Điểm nằm ngoài vùng 20 km";
        return false;
    }
    const uint32_t start = graph_.Nearest(from, 120, true);
    const uint32_t end = graph_.Nearest(to, 180, false);
    if (start == kNone || end == kNone) {
        status = "Không có đường xe máy gần điểm";
        return false;
    }
    if (start == end) {
        status = "Bạn đã gần điểm đến";
        return false;
    }

    try {
        Array<uint32_t> edges;
        if (!graph_.Find(start, end, edges)) {
            status = "Không có tuyến trong vùng này";
            return false;
        }
        if (edges.size() >= 8192) {
            status = "Tuyến quá nhiều điểm";
            return false;
        }
        const auto xy = [&](uint32_t id) -> Point {
            return {static_cast<float>(graph_.nodes[id].x), static_cast<float>(graph_.nodes[id].y)};
        };
        RouteEngine prepared;
        prepared.SetName(name);
        Append(prepared, xy(start), static_cast<uint8_t>(Maneuver::kTrack), "");
        Point before = xy(start);
        for (size_t i = 0; i < edges.size(); ++i) {
            const Arc& arc = graph_.arcs[edges[i]];
            Point at = xy(arc.destination);
            Maneuver turn = Maneuver::kArrive;
            String label = name;
            if (i + 1 < edges.size()) {
                const Arc& next = graph_.arcs[edges[i + 1]];
                const bool junction = graph_.End(arc.destination) - graph_.Begin(arc.destination) >= 3 ||
                                      next.street != arc.street;
                turn = TurnAt(before, at, xy(next.destination), junction);
                label = names_[next.street].name;
            }
            Append(prepared, at, static_cast<uint8_t>(turn), label);
            before = at;
        }
        prepared.Start();
        route = std::move(prepared);
        status = "Đã tính tuyến offline";
        return true;
    } catch (const std::bad_alloc&) {
        status = "Không đủ bộ nhớ tính tuyến";
        return false;
    }
}
}  // namespace Offline
