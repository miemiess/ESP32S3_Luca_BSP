# 本板的装配。公开依赖用到的 ESP32S3_Luca_BSP 组件，业务代码只需 PRIV_REQUIRES bsp_board
idf_component_register(SRCS "bsp_board.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp32s3_key esp32s3_led ws2812)
