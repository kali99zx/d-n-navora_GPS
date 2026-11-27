#include "light_relay.h"

#include <driver/gpio.h>

#include "board_config.h"

namespace {
constexpr auto kPin = static_cast<gpio_num_t>(BoardConfig::kLightRelay);
constexpr uint32_t LevelFor(bool on) {
    return on != BoardConfig::kLightRelayActiveLow;
}
}  // namespace

bool LightRelay::Begin() {
    ready_ = false;
    on_ = false;
    // Preload OFF before enabling the output driver.
    if (gpio_set_level(kPin, LevelFor(false)) != ESP_OK) return false;
    gpio_config_t config{};
    config.pin_bit_mask = 1ULL << kPin;
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = BoardConfig::kLightRelayActiveLow ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    config.pull_down_en = BoardConfig::kLightRelayActiveLow ? GPIO_PULLDOWN_DISABLE : GPIO_PULLDOWN_ENABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    ready_ = gpio_config(&config) == ESP_OK;
    return ready_;
}

bool LightRelay::Set(bool on) {
    if (!ready_ || gpio_set_level(kPin, LevelFor(on)) != ESP_OK) return false;
    on_ = on;
    return true;
}
