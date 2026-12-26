#include "deye_core.h"
#include "esp_log.h"

static const char *TAG = "deye_core";

esp_err_t deye_core_init(void)
{
    ESP_LOGI(TAG, "Initializing Deye Core components...");
    
    // Initialize protocols
    // TODO: Add V5 and Modbus initialization
    
    ESP_LOGI(TAG, "Deye Core initialized successfully");
    return ESP_OK;
}

const char* deye_core_version(void)
{
    return "3.0.0";
}

const char* deye_core_tag(void)
{
    return TAG;
}