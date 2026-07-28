// data_types.h

#include <stdint.h>

typedef enum {
    CMD_TURN_ON,
    CMD_TURN_OFF,
    CMD_SET_SPEED
} command_type_t;

// Structure for outgoing telemetry (Sensors -> MQTT)
typedef struct {
    float temperature;
    float humidity;
    uint32_t timestamp;
} telemetry_data_t;

// Structure for incoming remote control (MQTT -> Actuators)
typedef struct {
    command_type_t command;
    int payload_value;
} device_command_t;
