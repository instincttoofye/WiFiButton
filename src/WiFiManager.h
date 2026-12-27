#pragma once

#include "esp_event.h"
#include <atomic>

class WiFiManager final {
    public:
        void begin();
        bool isConnected();
    private:
        static void wifiEventHandler(void *arg, esp_event_base_t eventBase, int32_t evnetId, void *eventData);
        std::atomic<bool> connected{false};
};