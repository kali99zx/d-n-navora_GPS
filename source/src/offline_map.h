#pragma once

#include <FS.h>

#include "offline_graph.h"

class RouteEngine;

namespace Offline {
struct Segment {
    int16_t ax, ay, bx, by;
    uint8_t style, reserved;
};
struct Place {
    int16_t x, y;
    uint8_t type, reserved[3];
    char name[68];
};
struct Street { char name[68]; };
static_assert(sizeof(Segment) == 10 && sizeof(Place) == 76 && sizeof(Street) == 68);

class Map {
public:
    static constexpr char kPath[] = "/navora/lam-dong-20km.nvm";
    bool Load(fs::FS& fs);
    bool Ready() const { return radius_m_ != 0; }
    const char* Error() const { return error_; }
    int Radius() const { return radius_m_; }
    Point Project(double lat, double lon) const;
    bool Contains(Point point) const;
    bool BuildRoute(Point from, Point to, const String& name, RouteEngine& route,
                    String& status) const;

    const Array<Segment>& Segments() const { return segments_; }
    const Array<Place>& Places() const { return places_; }
    const Graph& Roads() const { return graph_; }
    const char* StreetName(uint16_t id) const { return names_[id].name; }
    static const char* Category(uint8_t category);

private:
    Graph graph_;
    Array<Segment> segments_;
    Array<Place> places_;
    Array<Street> names_;
    const char* error_ = "Chưa đọc thẻ SD";
    double latitude_ = 0, longitude_ = 0, lon_scale_ = 1;
    uint32_t radius_m_ = 0;

    void Append(RouteEngine& route, Point point, uint8_t maneuver, const String& name) const;
};
}  // namespace Offline
