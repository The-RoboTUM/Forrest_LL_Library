#pragma once

#include "driver/i2c_master.h"

#define I2C_SDA_GPIO        21
#define I2C_SCL_GPIO        22
// #define I2C_FREQ_HZ         100000
#define I2C_FREQ_HZ         10000


#define I2C_GLITCH_CNT      7
#define I2C_XFER_TIMEOUT_MS 200
#define I2C_PORT_DEFAULT 0


#define RECEIVCE_TIMEOUT -1


extern i2c_master_bus_handle_t i2c_bus_handle;

void i2c_init(void);