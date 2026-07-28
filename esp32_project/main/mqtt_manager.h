/*
 * mqtt_manager.h - Public interface for Wi-Fi and MQTT connectivity
 */

#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the ESP32 network interface, Wi-Fi driver, and MQTT client.
 * 
 * @note This function must be called from app_main on startup. It boots up the
 *       underlying station mode (STA), connects to your access point, and spins 
 *       up the internal Espressif background event processing routines.
 */
void network_init(void);

/**
 * @brief FreeRTOS task loop that handles outbound telemetry serialization.
 * 
 * This task runs continuously on Core 0, blocking on the global `tx_queue`. 
 * When sensor data arrives, it awakens, formats the struct fields into a 
 * payload string (such as JSON), and publishes it directly to the MQTT broker.
 * 
 * @param pvParameters Pointer to task input parameters (typically NULL).
 * 
 * @warning This function contains an infinite loop and must never return.
 *          It must be launched using xTaskCreatePinnedToCore.
 */
void mqtt_transmitter_task(void *pvParameters);

#ifdef __cplusplus
}
#endif

#endif // MQTT_MANAGER_H
