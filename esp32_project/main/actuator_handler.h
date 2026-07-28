/*
 * actuator_handler.h - Public interface for physical hardware control
 */

#ifndef ACTUATOR_HANDLER_H
#define ACTUATOR_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes physical actuator hardware peripherals (e.g., GPIO, PWM, Relays).
 * 
 * @note This function must be called from the main setup sequence (app_main)
 *       before launching the actuator FreeRTOS task. It configures the physical 
 *       pins as outputs and sets safe default states (e.g., ensuring relays are OFF).
 */
void actuators_hardware_init(void);

/**
 * @brief FreeRTOS task loop that handles incoming device commands.
 * 
 * This task blocks indefinitely on the global `rx_queue`. When the MQTT manager
 * receives a command from the broker, it posts it to the queue, waking this task up 
 * to execute the hardware state change immediately.
 * 
 * @param pvParameters Pointer to task input parameters (typically NULL).
 * 
 * @warning This function contains an infinite loop and must never return.
 *          It must be launched using xTaskCreatePinnedToCore.
 */
void actuator_task(void *pvParameters);

/* 
 * Internal execution functions wrapped by the task loop.
 * (Declared here if other components or testing suites need direct access)
 */
void set_relay_state(bool turn_on);
void set_motor_speed(int speed_percentage);

#ifdef __cplusplus
}
#endif

#endif // ACTUATOR_HANDLER_H
