#pragma once

#include "driver/gpio.h"

class Button final {
    public:
        void begin();
        bool getState();
    private:
       static constexpr gpio_num_t BUTTON_PIN = GPIO_NUM_25;
};