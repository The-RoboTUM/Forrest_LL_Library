#include "imu_driver/type_definitions.h"


void read_complete_shtp_packet(uint8_t *payload,bool decode);
void imu_init(imu_config_t * imu_config);