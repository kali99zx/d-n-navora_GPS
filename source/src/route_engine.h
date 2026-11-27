#pragma once

#include <Arduino.h>
#include <FS.h>

#include <vector>

#include "gps_service.h"
#include "offline_graph.h"

enum class Maneuver : uint8_t {
    kStraight,
    kLeft,
    kRight,
    kSlightLeft,
    kSlightRight,
    kUTurn,
    kArrive,
    kTrack,
};

struct RoutePoint {
    double latitude = 0;
    double longitude = 0;
    Maneuver maneuver = Maneuver::kStraight;
    String street;
};

struct NavigationState {
    bool active = false;
    bool arrived = false;
    bool off_route = false;
    size_t target_index = 0;
    float target_distance_m = 0;
    float remaining_distance_m = 0;
    float bearing_deg = 0;
    int eta_minutes = 0;
    Maneuver maneuver = Maneuver::kStraight;
    String street;
};

class RouteEngine {
public:
    bool Load(fs::FS& fs, const char* path);
    bool Save(fs::FS& fs, const char* path) const;
    void Clear();
    bool AddPoint(double latitude, double longitude, Maneuver maneuver, const String& street, size_t point_limit = 512);
    void Start();
    void Update(const GpsSnapshot& gps);

    const Offline::Array<RoutePoint>& Points() const { return points_; }
    const NavigationState& State() const { return state_; }
    String Name() const { return name_; }
    void SetName(const String& name);
    static Maneuver ParseManeuver(const String& value);
    static const char* ManeuverName(Maneuver maneuver);

private:
    Offline::Array<RoutePoint> points_;
    Offline::Array<float> remaining_;
    NavigationState state_;
    String name_ = "Tuyến đường";

    static float DistanceMeters(double lat1, double lon1, double lat2, double lon2);
    static float BearingDegrees(double lat1, double lon1, double lat2, double lon2);
    float RemainingDistance(size_t from) const;
};

