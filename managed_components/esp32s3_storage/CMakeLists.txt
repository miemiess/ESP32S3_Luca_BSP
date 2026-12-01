idf_component_register(SRCS "esp32s3_nvs.c" "esp32s3_partition.c"
                       INCLUDE_DIRS "include"
                       REQUIRES nvs_flash esp_partition)
