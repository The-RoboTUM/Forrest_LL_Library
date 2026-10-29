#include "driver/i2c_master.h"
#include "i2c_utils/i2c_utils.h"
#include "esp_err.h"

i2c_master_bus_handle_t i2c_bus_handle = NULL;

static i2c_master_bus_config_t i2c_master_config = {
    .sda_io_num = I2C_SDA_GPIO,
    .scl_io_num = I2C_SCL_GPIO,
    .clk_source = I2C_CLK_SRC_DEFAULT,
    .glitch_ignore_cnt = I2C_GLITCH_CNT,
    .i2c_port = I2C_PORT_DEFAULT,
    .flags.enable_internal_pullup = true
};


void i2c_init(void){
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_master_config,&i2c_bus_handle));
}