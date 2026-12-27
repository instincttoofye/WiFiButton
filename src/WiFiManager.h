#pragma once

#include "esp_http_server.h"
#include "esp_event.h"

class WiFiManager final {
    public:
        void begin();
        bool isConnected();
    private:
        static void startServer();
        static void wifiEventHandler(void *arg, esp_event_base_t eventBase, int32_t evnetId, void *eventData);
        static http_handle_t server = nullptr;
};