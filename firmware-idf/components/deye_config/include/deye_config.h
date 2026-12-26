#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Deye Config components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_config_init(void);

/**
 * @brief Get configuration value
 * 
 * @param key Configuration key
 * @param value Configuration value buffer
 * @param max_len Maximum length of value buffer
 * @return esp_err_t 
 */
esp_err_t deye_config_get(const char *key, char *value, size_t max_len);

/**
 * @brief Set configuration value
 * 
 * @param key Configuration key
 * @param value Configuration value
 * @return esp_err_t 
 */
esp_err_t deye_config_set(const char *key, const char *value);

#ifdef __cplusplus
}
#endif