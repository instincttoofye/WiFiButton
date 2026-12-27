#include "LED.h"
#include "esp_err.h"

void LED::begin() {
    gpio_config_t ledConfig{};

    ledConfig.pin_bit_mask = (1ULL << LED_BUILTIN);
    ledConfig.mode = GPIO_MODE_INPUT_OUTPUT;
    ledConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    ledConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    ledConfig.intr_type = GPIO_INTR_DISABLE;

    ESP_ERROR_CHECK(gpio_config(&ledConfig));
}

void LED::setState(bool state) {
    gpio_set_level(LED_BUILTIN, state);
}

bool LED::getState() {
    return gpio_get_level(LED_BUILTIN);
}