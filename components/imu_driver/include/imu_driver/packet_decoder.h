#include <stdint.h>
#include "imu_driver/type_definitions.h"

motion_state_t decode_packet(uint8_t * packet,int total_len);