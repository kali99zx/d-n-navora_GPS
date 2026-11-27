#include <Arduino.h>
#include <SD_MMC.h>

#include "ble_route_service.h"
#include "board_config.h"
#include "branding.h"
#include "gps_service.h"
#include "light_relay.h"
#include "navigation_ui.h"
#include "route_engine.h"
#include "touch_controller.h"

namespace {
GpsService gps;
TouchController touch;
RouteEngine route;
BleRouteService ble;
LightRelay light_relay;
NavigationUi ui;
Offline::Map offline_map;
bool sd_ready = false;
uint32_t last_ui_ms = 0;
uint32_t last_navigation_ms = 0;
uint32_t last_touch_ms = 0;
bool touch_latched = false;
TouchPoint touch_start, touch_last;

int ReadBatteryPercent() {
    static uint32_t last_read = 0;
    static int filtered = 50;
    if (millis() - last_read < 2000)
        return filtered;
    last_read = millis();
    const uint32_t millivolts = analogReadMilliVolts(BoardConfig::kBatteryAdc) * 2;
    const int current = constrain(map(millivolts, 3300, 4200, 0, 100), 0, 100);
    filtered = (filtered * 3 + current) / 4;
    return filtered;
}

void InitializeStorage() {
    SD_MMC.setPins(BoardConfig::kSdClock, BoardConfig::kSdCommand, BoardConfig::kSdData0);
    sd_ready = SD_MMC.begin("/sdcard", true, false, 20000, 5);
    if (!sd_ready) {
        Serial.println("[SD] Khong khoi tao duoc SDIO 1-bit");
        return;
    }
    if (!SD_MMC.exists("/navora"))
        SD_MMC.mkdir("/navora");
    constexpr char route_path[] = "/navora/active.csv";
    if (!SD_MMC.exists(route_path)) {
        Serial.println("[ROUTE] Chưa có /navora/active.csv");
    } else if (route.Load(SD_MMC, route_path)) {
        Serial.printf("[ROUTE] Đã nạp %u điểm: %s\n",
                      static_cast<unsigned>(route.Points().size()), route.Name().c_str());
    } else {
        Serial.println("[ROUTE] File active.csv không hợp lệ. Hãy chạy tools/prepare_route.py.");
    }
}
}  // namespace

void setup() {
    const bool light_ready = light_relay.Begin();
    Serial.begin(115200);
    delay(100);
    if (!light_ready) Serial.println("[LIGHT] Không khởi tạo được relay IO2");
    pinMode(BoardConfig::kBootButton, INPUT_PULLUP);
    pinMode(BoardConfig::kBatteryAdc, INPUT);
    analogSetAttenuation(ADC_11db);

    ui.Begin();
    ui.Splash();
    const bool touch_ready = touch.Begin();
    gps.Begin();
    InitializeStorage();
    if (sd_ready) {
        const bool ready = offline_map.Load(SD_MMC);
        Serial.printf("[MAP] %s\n", ready ? "Đã nạp bản đồ offline 20 km" : offline_map.Error());
    }
    ui.SetOfflineMap(offline_map);
    const bool ble_ready = ble.Begin();
    Serial.printf("[%s] touch=%s sd=%s ble=%s GPS RX=%d TX=%d\n",
                  Branding::kDeviceName,
                  touch_ready ? "ok" : "fail", sd_ready ? "ok" : "fail",
                  ble_ready ? "ok" : "fail", BoardConfig::kGpsRx, BoardConfig::kGpsTx);
    delay(900);
}

void loop() {
    gps.Poll();
    ble.Poll(route, sd_ready ? static_cast<fs::FS*>(&SD_MMC) : nullptr);
    const uint32_t now = millis();

    if (now - last_touch_ms >= 35) {
        last_touch_ms = now;
        const TouchPoint point = touch.Read();
        if (point.pressed) {
            if (!touch_latched) touch_start = point;
            touch_last = point;
            touch_latched = true;
        } else if (touch_latched) {
            touch_latched = false;
            ui.HandleTouch(touch_start.x, touch_start.y,
                           touch_last.x - touch_start.x, touch_last.y - touch_start.y,
                           gps.Snapshot(), light_relay);
            last_ui_ms = 0;
        }
    }

    if (now - last_navigation_ms >= 500) {
        last_navigation_ms = now;
        route.Update(gps.Snapshot());
    }

    if (now - last_ui_ms >= 250) {
        last_ui_ms = now;
        const auto snapshot = gps.Snapshot();
        ui.Render(snapshot, route, ble, light_relay, sd_ready, ReadBatteryPercent());
        ui.ProcessRouteRequest(snapshot, route);
    }
    delay(2);
}

