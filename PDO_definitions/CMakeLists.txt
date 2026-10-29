idf_component_register(
    SRCS "object_dict.c" "cbs.c"
    INCLUDE_DIRS "." "../main/include"
    PRIV_REQUIRES "soes" "imu_driver" "freertos" "esp_timer"
)

idf_component_add_link_dependency(FROM soes)
