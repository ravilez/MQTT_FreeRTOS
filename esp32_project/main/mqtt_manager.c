/*
 * main/mqtt_manager.c - Implementation of Wi-Fi and MQTT connectivity
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "mqtt_client.h"

#include "data_types.h"
#include "mqtt_manager.h"

#define TAG "MQTT_MANAGER"

// Replace these with your actual local network credentials
#define WIFI_SSID      "MEO-4D7760"
#define WIFI_PASS      "ec64bd04cc"
#define MQTT_BROKER_URL "mqtt://192.168.1.111:1883" // uSPX5

// External references to the global queues initialized in main.c
extern QueueHandle_t tx_queue;
extern QueueHandle_t rx_queue;

static esp_mqtt_client_handle_t mqtt_client = NULL;
static bool is_mqtt_connected = false;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            is_mqtt_connected = true;
            esp_mqtt_client_subscribe(mqtt_client, "device/commands", 1);
            break;
            
        case MQTT_EVENT_DATA:
            // This event triggers when an inbound MQTT packet arrives!
            device_command_t inbound_cmd;
            if (strncmp(event->data, "ON", event->data_len) == 0) {
                inbound_cmd.command = CMD_TURN_ON;
                xQueueSend(rx_queue, &inbound_cmd, 0); // Pass to Actuator Task
            }
            break;
            
        default:
            break;
    }
}

/**
 * @brief Internal callback for handling Wi-Fi connection states
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Wi-Fi disconnected. Retrying connection...");
        is_mqtt_connected = false;
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ESP_LOGI(TAG, "Wi-Fi Connected! IP Address assigned. Starting MQTT Client...");
        // Boot up the MQTT client now that we have a valid internet connection
        esp_mqtt_client_start(mqtt_client);
    }
}

void mqtt_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URL,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    if (mqtt_client == NULL) {
        printf("MQTT_MANAGER: ERROR — Failed to init MQTT client.\n");
        return;
    }

    esp_err_t err = esp_mqtt_client_start(mqtt_client);
    if (err != ESP_OK) {
        printf("MQTT_MANAGER: ERROR — Failed to start MQTT client: %s\n",
               esp_err_to_name(err));
        return;
    }

    printf("MQTT_MANAGER: MQTT client started successfully.\n");
}

/**
 * @brief DEFINITION: Initializes the network drivers and prepares configurations
 */
void network_init(void) {
    // 1. Configure the Wi-Fi Station interface
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register Wi-Fi and IP assignment callbacks to the system event loop
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    // 2. Pre-configure the MQTT Client structure
    mqtt_start();
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
}

/**
 * @brief DEFINITION: Reads telemetry from Core 1 and publishes it across the network
 */
void mqtt_transmitter_task(void *pvParameters) {
    telemetry_data_t outbound_data;
    char json_buffer[128];

    ESP_LOGI(TAG, "MQTT transmitter thread active.");

    while (1) {
        // Block indefinitely until Core 1 pushes fresh sensor logs into the queue
        if (xQueueReceive(tx_queue, &outbound_data, portMAX_DELAY) == pdPASS) {
            // Drop packet if the network is physically down to keep the buffer clean
            if (is_mqtt_connected) {
                snprintf(json_buffer, sizeof(json_buffer), 
                         "{\"temp\":%.2f,\"hum\":%.2f,\"time\":%lu}", 
                         outbound_data.temperature, outbound_data.humidity, outbound_data.timestamp);
                
                esp_mqtt_client_publish(mqtt_client, "device/telemetry", json_buffer, 0, 1, 0);
                ESP_LOGI(TAG, "Published JSON to cloud: %s", json_buffer);
            } else {
                ESP_LOGW(TAG, "Data pulled from queue, but dropped: MQTT is offline.");
            }
        }
    }
}
