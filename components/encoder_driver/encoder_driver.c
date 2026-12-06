#include <stdio.h>
#include "esp_err.h"
#include "encoder_driver.h"
#include "i2c_utils/i2c_utils.h"
#include "driver/i2c_master.h"
#include <stdbool.h>


i2c_device_config_t encoder_config = {
    .dev_addr_length = I2C_ADDR_BIT_LEN_7,
    .device_address = ENCODER_I2C_ADDR,
    .scl_speed_hz = I2C_FREQ_HZ
};

i2c_master_dev_handle_t as5600_handle = NULL; //i think this is bad design. Maybe I should try using classes/ initiating the handle in main. Latter is better I think

void encoder_init(void){
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus_handle,&encoder_config,&as5600_handle));
}


void config_RAW_ANGLE(void){
    uint8_t addr = 0x0C;
    ESP_ERROR_CHECK(i2c_master_transmit(as5600_handle,&addr,sizeof(addr),RECEIVCE_TIMEOUT));
}


bool check_for_magnet(void) {
    uint8_t buf = 0;
    uint8_t stat_addr = ENCODER_STATUS_REGISTER;

    ESP_ERROR_CHECK(i2c_master_transmit_receive(
        as5600_handle,
        &stat_addr, sizeof(stat_addr),
        &buf, sizeof(buf),
        RECEIVCE_TIMEOUT
    ));

    config_RAW_ANGLE();
    return (buf & (1U << 5)) != 0;
}

uint16_t read_RAW_ANGLE(void){
    uint8_t buf[2] = {0};
    i2c_master_receive(as5600_handle,buf,sizeof(buf),RECEIVCE_TIMEOUT);
    return (uint16_t) ((buf[0] <<8) | (buf[1])) & ANGLE_MASK;
}


