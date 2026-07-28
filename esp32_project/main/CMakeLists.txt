# my_esp32_project/main/CMakeLists.txt
idf_component_register(
    SRCS 
        "main.c"
        "sensor_handler.c"
        "actuator_handler.c"
        "mqtt_manager.c"
    INCLUDE_DIRS 
        "."
)