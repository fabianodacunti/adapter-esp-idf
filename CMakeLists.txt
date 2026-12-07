# Component of the ESP-IDF: the adapter between the portable sensor libraries and the ESP-IDF drivers.
if(ESP_PLATFORM)
    idf_component_register(INCLUDE_DIRS "include")
endif()
