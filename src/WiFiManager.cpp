#include <stdio.h>

#include "WiFiManager.h"
#include "Config.h"
#include "esp_err.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include <string.h>
#include "nvs_flash.h"
#include "esp_wifi.h"

void WiFiManager::begin() {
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
        this
    ));
    
    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        wifiEventHandler,
        this
    ));
    
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
}

void WiFiManager::wifiEventHandler(
    void *arg,
    esp_event_base_t eventBase,
    int32_t eventId,
    void *eventData
) {

    auto *self = static_cast<WiFiManager *>(arg);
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
                    self->connected = false;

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

        self->connected = true;
    }
}

bool WiFiManager::isConnected() {
    return connected;
}