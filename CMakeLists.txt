# Component of the ESP-IDF: the adapter between the portable sensor libraries and the ESP-IDF drivers.
if(ESP_PLATFORM)
    idf_component_register(SRCS "src/adapter.c" "src/adapter_i2c.c"
                           INCLUDE_DIRS "include"
                           REQUIRES esp_driver_i2c
                           PRIV_REQUIRES esp_timer freertos)
endif()
