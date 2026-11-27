#include "ble_route_service.h"

#include <cstring>

#include "branding.h"
#include "route_engine.h"

namespace {
constexpr char kServiceUuid[] = "7f510001-1b15-4b55-9c5b-8f742a4da901";
constexpr char kRouteRxUuid[] = "7f510002-1b15-4b55-9c5b-8f742a4da901";
constexpr char kStatusTxUuid[] = "7f510003-1b15-4b55-9c5b-8f742a4da901";
}  // namespace

class BleRouteService::ServerCallbacks : public NimBLEServerCallbacks {
public:
    explicit ServerCallbacks(BleRouteService& owner) : owner_(owner) {}
    void onConnect(NimBLEServer*, NimBLEConnInfo&) override { owner_.connected_ = true; }
    void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
        owner_.connected_ = false;
        NimBLEDevice::startAdvertising();
    }

private:
    BleRouteService& owner_;
};

class BleRouteService::CharacteristicCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit CharacteristicCallbacks(BleRouteService& owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo&) override {
        owner_.QueueCommand(characteristic->getValue());
    }

private:
    BleRouteService& owner_;
};

bool BleRouteService::Begin() {
    queue_ = xQueueCreate(12, sizeof(Command));
    if (!queue_)
        return false;
    NimBLEDevice::init(Branding::kDeviceName);
    NimBLEDevice::setPower(3);
    NimBLEServer* server = NimBLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks(*this));
    NimBLEService* service = server->createService(kServiceUuid);
    auto* rx = service->createCharacteristic(kRouteRxUuid,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    rx->setCallbacks(new CharacteristicCallbacks(*this));
    auto* tx = service->createCharacteristic(kStatusTxUuid,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    tx->setValue("READY");
    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID(kServiceUuid);
    // The UTF-8 name and 128-bit service UUID do not fit in one legacy advertisement.
    NimBLEAdvertisementData response;
    if (!response.setName(Branding::kDeviceName)) return false;
    advertising->enableScanResponse(true);
    return advertising->setScanResponseData(response) && advertising->start();
}

void BleRouteService::QueueCommand(const std::string& value) {
    if (!queue_)
        return;
    size_t start = 0;
    while (start < value.size()) {
        const size_t end = value.find('\n', start);
        const size_t length = min((end == std::string::npos ? value.size() : end) - start,
                                  sizeof(Command::text) - 1);
        Command command{};
        memcpy(command.text, value.data() + start, length);
        command.text[length] = '\0';
        xQueueSend(queue_, &command, 0);
        if (end == std::string::npos)
            break;
        start = end + 1;
    }
}

void BleRouteService::HandleCommand(const String& raw, RouteEngine& route, fs::FS* storage) {
    String command = raw;
    command.trim();
    if (command == "CLEAR" || command == "BEGIN") {
        route.Clear();
        last_status_ = "Dang nhan tuyen";
        return;
    }
    if (command.startsWith("NAME|")) {
        route.SetName(command.substring(5));
        return;
    }
    if (command.startsWith("P|")) {
        const int p1 = command.indexOf('|', 2);
        const int p2 = command.indexOf('|', p1 + 1);
        const int p3 = command.indexOf('|', p2 + 1);
        if (p1 < 0 || p2 < 0) {
            last_status_ = "Loi dinh dang diem";
            return;
        }
        const double lat = command.substring(2, p1).toDouble();
        const double lon = command.substring(p1 + 1, p2).toDouble();
        const String maneuver = p3 < 0 ? command.substring(p2 + 1)
                                       : command.substring(p2 + 1, p3);
        const String street = p3 < 0 ? "" : command.substring(p3 + 1);
        last_status_ = route.AddPoint(lat, lon, RouteEngine::ParseManeuver(maneuver), street)
                           ? "Da nhan diem"
                           : "Diem khong hop le";
        return;
    }
    if (command == "END" || command == "START") {
        if (route.Points().size() < 2) {
            last_status_ = "Tuyen can it nhat 2 diem";
            return;
        }
        route.Start();
        if (storage)
            route.Save(*storage, "/navora/active.csv");
        last_status_ = "Da bat dau dan duong";
        return;
    }
    last_status_ = "Lenh BLE khong hop le";
}

void BleRouteService::Poll(RouteEngine& route, fs::FS* storage) {
    if (!queue_)
        return;
    Command command{};
    while (xQueueReceive(queue_, &command, 0) == pdTRUE)
        HandleCommand(String(command.text), route, storage);
}

