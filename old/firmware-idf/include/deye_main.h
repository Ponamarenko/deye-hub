#pragma once

#include <stdint.h>
#include "esp_err.h"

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
 * @brief Initialize Deye Network components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_network_init(void);

/**
 * @brief Initialize Deye Storage components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_storage_init(void);

/**
 * @brief Initialize Deye Config components
 * 
 * @return esp_err_t 
 */
esp_err_t deye_config_init(void);

/**
 * @brief Start HTTP server
 * 
 * @return esp_err_t 
 */
esp_err_t deye_http_server_start(void);

/**
 * @brief Start WebSocket server
 * 
 * @return esp_err_t 
 */
esp_err_t deye_websocket_server_start(void);

/**
 * @brief Update inverter data
 * 
 */
void deye_update_inverter_data(void);

/**
 * @brief Process scheduler tasks
 * 
 */
void deye_process_scheduler(void);

#ifdef __cplusplus
}
#endif