#include "Button.h"

void Button::begin() {
    gpio_config_t buttonConfig{};

    buttonConfig.pin_bit_mask = (1ULL << BUTTON_PIN);
    buttonConfig.mode = GPIO_MODE_INPUT;
    buttonConfig.pull_up_en = GPIO_PULLUP_ENABLE;
    buttonConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    buttonConfig.intr_type = GPIO_INTR_DISABLE;
    
    ESP_ERROR_CHECK(gpio_config(&buttonConfig));
}

bool Button::getState() {
    return gpio_get_level(BUTTON_PIN) == 0;
}