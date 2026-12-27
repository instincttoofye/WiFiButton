#pragma once

#include "driver/gpio.h"

class LED final {
    public:
        void begin();
        void setState(bool state);
        bool getState();
    private:
        static constexpr gpio_num_t LED_BUILTIN = GPIO_NUM_2;
};