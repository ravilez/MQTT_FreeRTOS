/* 
 * main/sensor_handler.c (Additions)
 */

#include "sensor_handler.h"
#include "data_types.h"
#include <time.h>

#include <stdlib.h> // Used for rand() in mock implementation
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"  
#include "freertos/queue.h"

extern QueueHandle_t tx_queue;

void sensor_task(void *pvParameters) {
    printf("[SENSOR_MODULE] Sensor task started.\n");

    telemetry_data_t reading;
    BaseType_t xStatus;

    while (1) {

        // Read sensors
        reading.temperature = read_hardware_temp_sensor();
        reading.humidity    = read_hardware_humidity_sensor();
        reading.timestamp = (uint32_t)time(NULL);

        // Send reading to the existing queue
        xStatus = xQueueSendToBack(tx_queue, &reading, 0);

        if (xStatus != pdPASS) {
            printf("[SENSOR_MODULE] WARNING: Sensor queue full, reading dropped.\n");
        }

        printf("[SENSOR_MODULE] Temp: %.2f °C | Humidity: %.2f %%\n",
               reading.temperature, reading.humidity);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief Initializes the physical sensor hardware peripherals
 */
void sensors_hardware_init(void) {
    // In a real project, initialize your I2C, SPI, or ADC peripheral here.
    // e.g., i2c_master_init();
    printf("[SENSOR_MODULE] Sensor hardware initialized.\n");
}

/**
 * @brief Returns the current physical temperature reading
 */
float read_hardware_temp_sensor(void) {
    // TODO: Replace this with actual driver code, such as:
    // return bmp280_read_temperature();
    
    // Mock implementation: Returns a stable room temp with minor random fluctuations
    float base_temp = 22.0f;
    float fluctuation = ((float)rand() / (float)RAND_MAX) * 0.4f - 0.2f; 
    return base_temp + fluctuation;
}

/**
 * @brief Returns the current physical humidity reading
 */
float read_hardware_humidity_sensor(void) {
    // TODO: Replace this with actual driver code
    
    // Mock implementation: Returns a stable relative humidity percentage
    float base_humidity = 45.0f;
    float fluctuation = ((float)rand() / (float)RAND_MAX) * 1.0f - 0.5f;
    return base_humidity + fluctuation;
}
