/*
 * sensor_handler.h - Public interface for sensor acquisition and processing
 */

#ifndef SENSOR_HANDLER_H
#define SENSOR_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the physical sensor hardware peripherals (e.g., I2C, SPI, ADC).
 * 
 * @note This function must be called from the main setup sequence (app_main) 
 *       before spawning the sensor FreeRTOS task. It sets up pins, clock lines,
 *       and checks device communication IDs.
 */
void sensors_hardware_init(void);

/**
 * @brief FreeRTOS task loop that periodically samples sensor data.
 * 
 * This task runs on a strict periodic schedule using vTaskDelayUntil. It reads
 * data from the physical drivers, populates a telemetry struct, and pushes it 
 * into the global `tx_queue` for the MQTT manager to process.
 * 
 * @param pvParameters Pointer to task input parameters (typically NULL).
 * 
 * @warning This function contains an infinite loop and must never return. 
 *          It must be launched using xTaskCreatePinnedToCore.
 */
void sensor_task(void *pvParameters);

/* 
 * Mock low-level hardware read functions used internally by the task.
 * (Declared here if you need to test or call them individually)
 */
float read_hardware_temp_sensor(void);
float read_hardware_humidity_sensor(void);

#ifdef __cplusplus
}
#endif

#endif // SENSOR_HANDLER_H
