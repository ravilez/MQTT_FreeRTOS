/*
 * main.c - Core Entry Point for ESP32 FreeRTOS/MQTT Architecture
 */

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_sntp.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

// Include your custom project headers here
#include "data_types.h"
#include "sensor_handler.h"
#include "actuator_handler.h"
#include "mqtt_manager.h"

#define TAG "MAIN_APP"

// Global Queue Handles declared externally in other modules
QueueHandle_t tx_queue = NULL;
QueueHandle_t rx_queue = NULL;

/**
 * @brief Initialize underlying system storage and network interfaces
 */
static void system_init(void) {
    // 1. Initialize Non-Volatile Storage (NVS) needed by Wi-Fi/Wi-Fi drivers
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. Initialize the TCP/IP stack network interface
    ESP_ERROR_CHECK(esp_netif_init());

    // 3. Create the system default event loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());

}

static void init_sntp(void)
{
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();
}


/**
 * @brief Main application entry point running on FreeRTOS
 */
void app_main(void) {
    printf("[INIT] Starting ESP32 Framework Initialization...\n");

    // 1. Initialize Essential System Foundations
    system_init();

    // 2. Create Thread-Safe Inter-Task Interprocess Communications (IPC)
    // Allocates uniform, fixed-size slots directly on the FreeRTOS heap
    tx_queue = xQueueCreate(10, sizeof(telemetry_data_t));
    if (tx_queue == NULL) {
        printf("[ERROR] Failed to create Outbound Telemetry Queue!\n");
        esp_restart();
    }

    rx_queue = xQueueCreate(10, sizeof(device_command_t));
    if (rx_queue == NULL) {
        printf("[ERROR] Failed to create Inbound Command Queue!\n");
        esp_restart();
    }
    printf("[INIT] Inter-task Communication Queues created successfully.\n");

    // 3. Initialize Physical Hardware Modules
    sensors_hardware_init();
    actuators_hardware_init();
    printf("[INIT] Physical Peripheral Drivers established.\n");

    // 4. Spawn Local Control & Telemetry Tasks on Core 1 (App CPU)
    // This protects hardware loops from network stack stalls or fluctuations
    xTaskCreatePinnedToCore(
        sensor_task,              // Pointer to function matching void task(void*)
        "SensorTask",             // Debugging name string
        3072,                     // Stack size allocated in bytes (3KB)
        NULL,                     // Task parameters pointer
        3,                        // Priority level (Medium)
        NULL,                     // Task handle reference output
        1                         // Pinned Core ID: 1
    );

    xTaskCreatePinnedToCore(
        actuator_task,            // Pointer to function matching void task(void*)
        "ActuatorTask",           // Debugging name string
        3072,                     // Stack size allocated in bytes (3KB)
        NULL,                     // Task parameters pointer
        4,                        // Priority level (High - commands need fast processing)
        NULL,                     // Task handle reference output
        1                         // Pinned Core ID: 1
    );
    printf("[INIT] Core 1 Application Tasks spawned.\n");

    // 5. Spawn Network Engine and Transmitters on Core 0 (Protocol CPU)
    // This allows the Wi-Fi driver, TCP/IP stack, and MQTT Client to process concurrently
    xTaskCreatePinnedToCore(
        mqtt_transmitter_task,    // Outbound MQTT publishing engine loop
        "MqttTxTask",             // Debugging name string
        4096,                     // Stack size allocated in bytes (4KB for handling strings)
        NULL,                     // Task parameters pointer
        3,                        // Priority level (Medium-High)
        NULL,                     // Task handle reference output
        0                         // Pinned Core ID: 0
    );

    // Initialize Network Stack (Connects Wi-Fi, configures MQTT stack client internals)
    network_init();
    printf("[INIT] Core 0 Communication Engines initialized.\n");

    // Initialize SNTP for time synchronization
    init_sntp();

    printf("[INIT] Main setup sequence done. app_main task will now self-terminate.\n");
    // FreeRTOS tasks (including app_main) must never return. Delete the setup context thread.
    vTaskDelete(NULL);
}
