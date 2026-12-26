#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Deye Storage components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_storage_init(void);

/**
 * @brief Store register data
 * 
 * @param address Register address
 * @param value Register value
 * @return esp_err_t 
 */
esp_err_t deye_storage_set_register(uint16_t address, uint16_t value);

/**
 * @brief Get register data
 * 
 * @param address Register address
 * @param value Pointer to store value
 * @return esp_err_t 
 */
esp_err_t deye_storage_get_register(uint16_t address, uint16_t *value);

#ifdef __cplusplus
}
#endif