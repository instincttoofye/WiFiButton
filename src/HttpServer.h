#pragma once

#include "esp_http_server.h"

#include "Button.h"
#include "LED.h"

class HttpServer final {
    public:
        void begin();
        bool isRunning();
        HttpServer(Button &button, LED &led);
    private:
        httpd_handle_t server = nullptr;
        static esp_err_t getButtonState(httpd_req_t *req);
        static esp_err_t getLedState(httpd_req_t *req);
        static esp_err_t getOverallState(httpd_req_t *req);
        void registerRoute(const char *uri, httpd_method_t method, esp_err_t (*handler)(httpd_req_t *));
        Button &button;
        LED &led;
};