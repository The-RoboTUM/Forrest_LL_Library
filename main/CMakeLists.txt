idf_component_register(SRCS "main.c" 
                            "imu_task.c" 
                            "ethercat_task.c"
                            "led.c"
                            
                    INCLUDE_DIRS "include" 
                    REQUIRES "SPI_funcs" 
                             "soes" 
                             "ecat_app" 
                             "PDO_definitions" 
                             "imu_driver"
                             "esp_timer"
                             "driver"
                             "encoder_driver")


