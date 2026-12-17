idf_component_register(SRCS "pot_lcd.c"
                       INCLUDE_DIRS "."
                       REQUIRES hd44780
                       esp_driver_i2c
                       esp_driver_gpio
                       esp_adc
                       )
