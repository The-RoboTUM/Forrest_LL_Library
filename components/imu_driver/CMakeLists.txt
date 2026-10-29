idf_component_register(SRCS
                        "i2C_BNO085.c"
                        "packet_decoder.c"
                        "type_definitions.c"
                    INCLUDE_DIRS
                        "include" "../../main/include"
                    REQUIRES
                        "driver"
                        "i2c_utils"
                        "esp_timer"
)
                       