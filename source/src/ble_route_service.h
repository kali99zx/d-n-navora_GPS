#pragma once

#include <Arduino.h>
#include <FS.h>
#include <NimBLEDevice.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

class RouteEngine;

class BleRouteService {
public:
    bool Begin();
    void Poll(RouteEngine& route, fs::FS* storage);
    bool Connected() const { return connected_; }
    String LastStatus() const { return last_status_; }

private:
    struct Command {
        char text[192];
    };

    class ServerCallbacks;
    class CharacteristicCallbacks;
    friend class ServerCallbacks;
    friend class CharacteristicCallbacks;

    QueueHandle_t queue_ = nullptr;
    bool connected_ = false;
    String last_status_ = "BLE san sang";

    void QueueCommand(const std::string& value);
    void HandleCommand(const String& command, RouteEngine& route, fs::FS* storage);
};

