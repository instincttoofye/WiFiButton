#include <stdio.h>
#include <string.h>
#include <atomic>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_err.h"
#include "esp_netif_ip_addr.h"
#include "esp_http_server.h"
#include "driver/gpio.h"
#include "cJSON.h"
#include "Config.h"

constexpr gpio_num_t BUTTON_PIN = GPIO_NUM_25;
constexpr gpio_num_t LED_BUILTIN = GPIO_NUM_2;

static httpd_handle_t server = nullptr;

static std::atomic<bool> buttonState{false};
static std::atomic<bool> ledState{false};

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
    bool state = buttonState.load();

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
    bool state = ledState.load();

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
    bool stateLED = ledState.load();
    bool stateButton = buttonState.load();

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

static void wifiEventHandler(
    void *arg,
    esp_event_base_t eventBase,
    int32_t eventId,
    void *eventData
) {
    if(eventBase == WIFI_EVENT) {
        switch(eventId) {
            case WIFI_EVENT_STA_START: {
                printf("WiFi started\n");
            
                esp_err_t err = esp_wifi_connect();
                printf("Connect attempt: %s\n", esp_err_to_name(err));
            
                break;
            }
            
            case WIFI_EVENT_STA_CONNECTED:
                printf("Connected to network\n");
                break;

                case WIFI_EVENT_STA_DISCONNECTED: {
                    auto *data =
                        static_cast<wifi_event_sta_disconnected_t *>(eventData);
                
                    printf("Disconnect reason: %d\n", data->reason);
                
                    esp_err_t err = esp_wifi_connect();
                    printf("Reconnect attempt: %s\n", esp_err_to_name(err));
                
                    break;
                }
        }
    }
    else if (eventBase == IP_EVENT && eventId == IP_EVENT_STA_GOT_IP) {
        auto *data = static_cast<ip_event_got_ip_t *>(eventData);

        printf("IP address: " IPSTR "\n", IP2STR(&data->ip_info.ip));

        startServer();
    }
}

extern "C" void app_main() {
    gpio_config_t buttonConfig{};

    buttonConfig.pin_bit_mask = (1ULL << BUTTON_PIN);
    buttonConfig.mode = GPIO_MODE_INPUT;
    buttonConfig.pull_up_en = GPIO_PULLUP_ENABLE;
    buttonConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    buttonConfig.intr_type = GPIO_INTR_DISABLE;
    
    ESP_ERROR_CHECK(gpio_config(&buttonConfig));

    gpio_config_t ledConfig{};

    ledConfig.pin_bit_mask = (1ULL << LED_BUILTIN);
    ledConfig.mode = GPIO_MODE_INPUT_OUTPUT;
    ledConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    ledConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    ledConfig.intr_type = GPIO_INTR_DISABLE;

    ESP_ERROR_CHECK(gpio_config(&ledConfig));

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&config));


    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    wifi_config_t wifiConfig{};

    strcpy(reinterpret_cast<char *>(wifiConfig.sta.ssid), WIFI_SSID);
    strcpy(reinterpret_cast<char *>(wifiConfig.sta.password), WIFI_PASSWORD);
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifiConfig));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        wifiEventHandler,
        nullptr
    ));
    
    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        wifiEventHandler,
        nullptr
    ));
    
    ESP_ERROR_CHECK(esp_wifi_start());

    bool wasPressed = false;

    while (1) {
        buttonState = gpio_get_level(BUTTON_PIN) == 0;
        ledState = gpio_get_level(LED_BUILTIN);

        if(buttonState){
            gpio_set_level(LED_BUILTIN, 1);
            //ledState = true;
        }
        else {
            gpio_set_level(LED_BUILTIN, 0);
            //ledState = false;
        }
    
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}