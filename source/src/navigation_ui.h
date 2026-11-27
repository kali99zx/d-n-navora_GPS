#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

#include "ble_route_service.h"
#include "gps_service.h"
#include "light_relay.h"
#include "offline_map.h"
#include "route_engine.h"

enum class UiPage : uint8_t { kNavigation, kMap, kGps, kLight };

class NavigationUi {
public:
    NavigationUi();
    bool Begin();
    void Splash();
    void SetPage(UiPage page) { page_ = page; }
    UiPage Page() const { return page_; }
    void SetOfflineMap(const Offline::Map& map);
    void HandleTouch(int16_t x, int16_t y, int16_t dx, int16_t dy, const GpsSnapshot& gps,
                     LightRelay& light_relay);
    void ProcessRouteRequest(const GpsSnapshot& gps, RouteEngine& route);
    void Render(const GpsSnapshot& gps, const RouteEngine& route,
                const BleRouteService& ble, const LightRelay& light_relay,
                bool sd_ready, int battery_percent);

private:
    SPIClass display_spi_{HSPI};
    Adafruit_ILI9341 display_;
    GFXcanvas16 canvas_;
    UiPage page_ = UiPage::kNavigation;
    const Offline::Map* offline_map_ = nullptr;
    Offline::Point map_center_, picked_;
    String picked_name_, map_status_;
    bool follow_gps_ = true, show_places_ = false, has_pick_ = false, route_request_ = false;
    bool light_write_failed_ = false;
    uint8_t zoom_ = 2, place_filter_ = 7;
    size_t place_page_ = 0;
    std::vector<uint16_t> place_order_;

    Offline::Point MapCenter(const GpsSnapshot& gps) const;
    float MapScale() const;
    void DrawOfflineMap(const GpsSnapshot& gps, const RouteEngine& route);
    void DrawPlaces();
    void OpenPlaces(const GpsSnapshot& gps);
    void HandleMapTouch(int16_t x, int16_t y, int16_t dx, int16_t dy, const GpsSnapshot& gps);
    void MapButton(int x, int y, int w, const char* label, uint16_t text = 0);

    static constexpr uint16_t kBg = 0x0843;
    static constexpr uint16_t kPanel = 0x10E7;
    static constexpr uint16_t kPanel2 = 0x194A;
    static constexpr uint16_t kText = 0xEF7D;
    static constexpr uint16_t kMuted = 0x7C10;
    static constexpr uint16_t kCyan = 0x05FF;
    static constexpr uint16_t kMint = 0x4FF3;
    static constexpr uint16_t kOrange = 0xFD28;
    static constexpr uint16_t kRed = 0xF2AA;

    void DrawHeader(const GpsSnapshot& gps, const BleRouteService& ble, int battery_percent);
    void DrawTabs();
    void DrawNavigation(const GpsSnapshot& gps, const RouteEngine& route);
    void DrawMap(const GpsSnapshot& gps, const RouteEngine& route);
    void DrawGps(const GpsSnapshot& gps, bool sd_ready);
    void DrawLight(const LightRelay& light_relay);
    void DrawTurnArrow(int16_t cx, int16_t cy, Maneuver maneuver, uint16_t color, uint8_t scale);
    void DrawPill(int16_t x, int16_t y, int16_t width, const String& text, uint16_t color);
    void DrawCentered(const String& text, int16_t x, int16_t y, uint8_t size, uint16_t color, int max_width = 292);
    static String FormatDistance(float meters);
};

