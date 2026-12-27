#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "Button.h"
#include "LED.h"
#include "WiFiManager.h"
#include "HttpServer.h"

Button button;
LED led;
WiFiManager wifiManager;
HttpServer httpServer(button, led);

extern "C" void app_main() {
    button.begin();
    led.begin();
    wifiManager.begin();

    while (1) {
        if (wifiManager.isConnected() && !httpServer.isRunning()) {
            httpServer.begin();
        }

        led.setState(button.getState());

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}