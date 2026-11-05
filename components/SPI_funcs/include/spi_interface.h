#pragma once
#include "driver/spi_master.h"

//bool init_spi(spi_device_handle_t *etherCat_handle);

void basic_init(spi_device_handle_t *etherCat_handle);
bool read_byte_test(spi_device_handle_t *etherCat_handle);
bool read_hw_cfg(spi_device_handle_t *etherCat_handle);
void esp_spi_general_read(spi_device_handle_t *etherCat_handle, uint16_t addr,void * buffer, uint16_t len_byte);
void esp_spi_general_write(spi_device_handle_t *etherCat_handle, uint16_t addr,void * buffer, uint16_t len_byte);


extern spi_device_handle_t etherCat_global_handle;