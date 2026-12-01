idf_component_register(SRCS "bsp_time.c" "bsp_crc32.c" "bsp_color.c" "bsp_pcm.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES esp_timer)
