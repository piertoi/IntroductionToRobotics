idf_component_register(
SRCS "main.cpp"
INCLUDE_DIRS "."
PRIV_REQUIRES
esp_driver_gpio
esp_rom
esp_adc
esp_timer
)