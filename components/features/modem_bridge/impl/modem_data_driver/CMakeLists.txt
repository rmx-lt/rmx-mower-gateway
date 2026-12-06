idf_component_register(SRCS "src/modem_data_driver.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES esp_driver_uart freertos)
