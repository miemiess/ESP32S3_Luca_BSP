idf_component_register(SRCS "esp32s3_power.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES esp_driver_gpio esp_hw_support esp_pm spi_flash)
