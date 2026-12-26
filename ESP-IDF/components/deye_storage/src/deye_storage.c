#include "deye_storage.h"
#include "esp_log.h"

static const char *TAG = "deye_storage";

esp_err_t deye_storage_init(void)
{
    ESP_LOGI(TAG, "Initializing Deye Storage components...");
    return ESP_OK;
}

esp_err_t deye_storage_set_register(uint16_t address, uint16_t value)
{
    ESP_LOGD(TAG, "Setting register %04X = %04X", address, value);
    return ESP_OK;
}

esp_err_t deye_storage_get_register(uint16_t address, uint16_t *value)
{
    if (!value) {
        return ESP_ERR_INVALID_ARG;
    }
    
    *value = 0; // TODO: Implement actual storage
    ESP_LOGD(TAG, "Getting register %04X = %04X", address, *value);
    return ESP_OK;
}