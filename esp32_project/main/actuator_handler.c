/*
 * actuator_handler.c - Implementation of physical hardware control loops
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "driver/gpio.h"    // ESP-IDF standard GPIO driver

#include "data_types.h"
#include "actuator_handler.h"

#define TAG "ACTUATOR_MODULE"

// Define physical ESP32 pins (adjust according to your schematic)
#define RELAY_GPIO_PIN    22
#define MOTOR_PWM_PIN     23

// External reference to the global command queue initialized in main.c
extern QueueHandle_t rx_queue;

/**
 * @brief Initializes physical actuator hardware peripherals
 */
void actuators_hardware_init(void) {
    // 1. Configure the Relay Pin as a standard output
    gpio_reset_pin(RELAY_GPIO_PIN);
    gpio_set_direction(RELAY_GPIO_PIN, GPIO_MODE_OUTPUT);
    
    // 2. FORCE SAFE BOOT STATE: Turn relay off immediately on startup
    gpio_set_level(RELAY_GPIO_PIN, 0);

    // 3. (Optional) Initialize PWM/LEDC drivers for your motor pins here
    // example_pwm_init(MOTOR_PWM_PIN);

    printf("[%s] Hardware GPIO pins initialized to safe startup states.\n", TAG);
}

/**
 * @brief High-priority, event-driven FreeRTOS task loop
 */
void actuator_task(void *pvParameters) {
    device_command_t inbound_cmd;

    printf("[%s] Event loop started. Waiting for incoming MQTT commands...\n", TAG);

    while (1) {
        // Block indefinitely (portMAX_DELAY) until a message arrives in the queue.
        // This task consumes 0% CPU execution time while waiting.
        if (xQueueReceive(rx_queue, &inbound_cmd, portMAX_DELAY) == pdPASS) {
            
            // Process the received command based on its type
            switch (inbound_cmd.command) {
                case CMD_TURN_ON:
                    set_relay_state(true);
                    break;

                case CMD_TURN_OFF:
                    set_relay_state(false);
                    break;

                case CMD_SET_SPEED:
                    set_motor_speed(inbound_cmd.payload_value);
                    break;

                default:
                    printf("[%s] Warning: Received unknown command ID: %d\n", TAG, inbound_cmd.command);
                    break;
            }
        }
    }
}

/**
 * @brief Toggles the physical GPIO relay state
 */
void set_relay_state(bool turn_on) {
    if (turn_on) {
        gpio_set_level(RELAY_GPIO_PIN, 1);
        printf("[%s] HARDWARE ACTION: Relay turned ON\n", TAG);
    } else {
        gpio_set_level(RELAY_GPIO_PIN, 0);
        printf("[%s] HARDWARE ACTION: Relay turned OFF\n", TAG);
    }
}

/**
 * @brief Updates physical motor controller speed output
 */
void set_motor_speed(int speed_percentage) {
    // Sanity check incoming payload boundaries to prevent hardware damage
    if (speed_percentage < 0) speed_percentage = 0;
    if (speed_percentage > 100) speed_percentage = 100;

    // Place actual LEDC/PWM register update calls here
    printf("[%s] HARDWARE ACTION: Adjusted motor speed to %d%%\n", TAG, speed_percentage);
}
