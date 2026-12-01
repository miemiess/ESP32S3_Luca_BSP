idf_component_register(SRCS "esp32s3_console.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES esp_driver_usb_serial_jtag vfs)
