#include <stdio.h>

#include "HttpServer.h"
#include "esp_err.h"
#include "cJSON.h"
#include "lwip/sockets.h"
#include "lwip/tcp.h"

HttpServer::HttpServer(Button &button, LED &led)
    : button(button), led(led) {}

void HttpServer::begin() {
    if (server != nullptr) return;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    ESP_ERROR_CHECK(httpd_start(&server, &config));

    registerRoute("/button/state", HTTP_GET, getButtonState);
    registerRoute("/led/state", HTTP_GET, getLedState);
    registerRoute("/full/state", HTTP_GET, getOverallState);

    printf("HTTP server started\n");
}

void HttpServer::registerRoute(const char *uri, httpd_method_t method, esp_err_t (*handler)(httpd_req_t *)) {
    httpd_uri_t route{};

    route.uri = uri;
    route.method = method;
    route.handler = handler;
    route.user_ctx = this;

    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &route));
}

esp_err_t HttpServer::getButtonState(httpd_req_t *req) {
    auto *self = static_cast<HttpServer *>(req->user_ctx);
    bool state = self->button.getState();

    printf("GET request: state = %d\n", state);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    return httpd_resp_send(
        req,
        state ? "{\"state\":true}" : "{\"state\":false}",
        HTTPD_RESP_USE_STRLEN
    );
}

esp_err_t HttpServer::getLedState(httpd_req_t *req) {
    auto *self = static_cast<HttpServer *>(req->user_ctx);
    bool state = self->led.getState();

    printf("GET request: state = %d\n", state);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    return httpd_resp_send(
        req,
        state ? "{\"led state\":\"on\"}" : "{\"led state\":\"off\"}",
        HTTPD_RESP_USE_STRLEN
    );
}
esp_err_t HttpServer::getOverallState(httpd_req_t *req) {
    auto *self = static_cast<HttpServer *>(req->user_ctx);
    bool stateLED = self->led.getState();
    bool stateButton = self->button.getState();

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

    int sockfd = httpd_req_to_sockfd(req);
    int flag = 1;

    if (setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)) != 0) {
        printf("Failed to disable Nagle\n");
    }

    esp_err_t err = httpd_resp_send(
        req, response, HTTPD_RESP_USE_STRLEN
    );

    cJSON_free(response);
    cJSON_Delete(root);

    return err;
}

bool HttpServer::isRunning() {
    return server != nullptr;
}