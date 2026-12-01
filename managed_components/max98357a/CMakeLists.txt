idf_component_register(SRCS "max98357a.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2s
                       PRIV_REQUIRES esp_driver_gpio)
