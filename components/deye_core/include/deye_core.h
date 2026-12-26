#pragma once

#include "esp_err.h"
#include "esp_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize Deye Core components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_core_init(void);

/**
 * @brief Get core version information
 * 
 * @return const char* 
 */
const char* deye_core_version(void);

/**
 * @brief Get core log tag
 * 
 * @return const char* 
 */
const char* deye_core_tag(void);

#ifdef __cplusplus
}
#endif