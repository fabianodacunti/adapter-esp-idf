# Component of the ESP-IDF: the adapter between the portable sensor libraries and the ESP-IDF drivers.
if(ESP_PLATFORM)
    idf_component_register(SRCS "src/adapter.c"
                           INCLUDE_DIRS "include"
                           PRIV_REQUIRES esp_timer freertos)
endif()
