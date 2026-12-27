#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_http_server.h"
#include "esp_err.h"
#include "cJSON.h"
#include "Button.h"
#include "LED.h"
#include "WiFiManager.h"

static httpd_handle_t server = nullptr;

Button button;
LED led;
WiFiManager wifiManager;

static void registerRoute(
    const char *uri,
    httpd_method_t method,
    esp_err_t (*handler)(httpd_req_t *)
) {
    httpd_uri_t route{};

    route.uri = uri;
    route.method = method;
    route.handler = handler;
    route.user_ctx = nullptr;

    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &route));
}

static esp_err_t getButtonState(httpd_req_t *req) {
    bool state = button.getState();

    printf("GET request: state = %d\n", state);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    return httpd_resp_send(
        req,
        state ? "{\"state\":true}" : "{\"state\":false}",
        HTTPD_RESP_USE_STRLEN
    );
}
static esp_err_t getLedState(httpd_req_t *req) {
    bool state = led.getState();

    printf("GET request: state = %d\n", state);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    return httpd_resp_send(
        req,
        state ? "{\"led state\":\"on\"}" : "{\"led state\":\"off\"}",
        HTTPD_RESP_USE_STRLEN
    );
}

static esp_err_t getOverallState(httpd_req_t *req) {
    bool stateLED = led.getState();
    bool stateButton = button.getState();

    printf("GET request: led state = %d\n", stateLED);
    printf("button state = %d\n", stateButton);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    cJSON *root = cJSON_CreateObject();

    if (root == nullptr) {
        return httpd_resp_send_err(
            req, HTTPD_500_INTERNAL_SERVER_ERROR,
            "Allocation failed"
        );
    }

    cJSON_AddStringToObject(root, "ledState", stateLED ? "on" : "off");
    cJSON_AddStringToObject(root, "buttonState", stateButton ? "on" : "off");

    char *response = cJSON_PrintUnformatted(root);

    if (response == nullptr) {
        cJSON_Delete(root);
        return httpd_resp_send_err(
            req, HTTPD_500_INTERNAL_SERVER_ERROR,
            "Serialization failed"
        );
    }

    esp_err_t err = httpd_resp_send(
        req, response, HTTPD_RESP_USE_STRLEN
    );

    cJSON_free(response);
    cJSON_Delete(root);

    return err;
}

static void startServer() {
    if (server != nullptr) return;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    ESP_ERROR_CHECK(httpd_start(&server, &config));

    registerRoute("/button/state", HTTP_GET, getButtonState);
    registerRoute("/led/state", HTTP_GET, getLedState);
    registerRoute("/full/state", HTTP_GET, getOverallState);

    printf("HTTP server started\n");
}

extern "C" void app_main() {
    button.begin();
    led.begin();
    wifiManager.begin();

    while (1) {
        if (wifiManager.isConnected() && server == nullptr) {
            startServer();
        }

        led.setState(button.getState());

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}