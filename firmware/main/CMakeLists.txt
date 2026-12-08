idf_component_register(SRCS "main.c" "pd_port.c" INCLUDE_DIRS "."
  REQUIRES dfuk_core fusb302 esp_driver_gpio esp_driver_i2c esp_driver_usb_serial_jtag esp_timer nvs_flash)
