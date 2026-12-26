#include "deye_network.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "esp_websocket_server.h"

static const char *TAG = "deye_network";

esp_err_t deye_network_init(void)
{
    ESP_LOGI(TAG, "Initializing Deye Network components...");
    return ESP_OK;
}

esp_err_t deye_http_server_start(void)
{
    ESP_LOGI(TAG, "Starting HTTP server...");
    return ESP_OK;
}

esp_err_t deye_websocket_server_start(void)
{
    ESP_LOGI(TAG, "Starting WebSocket server...");
    return ESP_OK;
}