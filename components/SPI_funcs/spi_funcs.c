#include "driver/spi_master.h"
#include "include/spi_interface.h"
#include "esp_log.h"
#include "esp_err.h"
#include "string.h"


#define PIN_SPI_MISO      12//19
#define PIN_SPI_MOSI      13//23
#define PIN_SPI_CLK       14
#define PIN_SPI_CS        15
#define PIN_SPI_RST       17
#define SPI_CLOCK_FREQ_HZ 3000000ULL

//#define SPI_CLOCK_FREQ_HZ 2000000ULL

#define BYTE_TEST_ADDR 0x0064
#define HW_CFG_ADDR 0x0074

#define READ 0x03
#define WRITE 0x02
#define BUFFER_MIN 4

//#define startup_debug
#undef startup_debug

spi_device_handle_t etherCat_global_handle;

static void basic_init(spi_device_handle_t *etherCat_handle){
    const spi_bus_config_t spi_bus_config = {
    .mosi_io_num = PIN_SPI_MOSI,
    .miso_io_num = PIN_SPI_MISO,
    .sclk_io_num = PIN_SPI_CLK,
    };

    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST,&spi_bus_config,SPI_DMA_DISABLED));

    const spi_device_interface_config_t etherCat_intf_config = {
        .command_bits = 0x08,
        .address_bits = 0x10,
        .spics_io_num = PIN_SPI_CS,
        .clock_speed_hz = SPI_CLOCK_FREQ_HZ,
        .queue_size = 1
    };

    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST,&etherCat_intf_config,etherCat_handle));

}



static bool read_byte_test(spi_device_handle_t *etherCat_handle){
    uint8_t rx_buffer[BUFFER_MIN] = {0};
    spi_transaction_t read_byte_test = {
        .cmd = READ,
        .addr = BYTE_TEST_ADDR,
        .rx_buffer = rx_buffer,
        .length = sizeof(rx_buffer) * 8
    };

    ESP_ERROR_CHECK(spi_device_polling_transmit(*etherCat_handle,&read_byte_test));
    #ifdef startup_debug
    ESP_LOG_BUFFER_HEXDUMP("BYTE_TEST",rx_buffer,4,ESP_LOG_INFO); 
    #endif
    const uint8_t expected_val[] = {0x21,0x43,0x65,0x87};
    if (memcmp(rx_buffer,expected_val,sizeof(expected_val) == 0)) return true;
    return true;
}

static bool read_hw_cfg(spi_device_handle_t *etherCat_handle){
    uint8_t rx_buffer[BUFFER_MIN] = {0};
    spi_transaction_t read_int_sts = {
        .cmd = READ,
        .addr = HW_CFG_ADDR,
        .rx_buffer = rx_buffer,
        .length = sizeof(rx_buffer) * 8
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(*etherCat_handle,&read_int_sts));
    #ifdef startup_debug
    ESP_LOG_BUFFER_HEXDUMP("HW_CFG",rx_buffer,4,ESP_LOG_INFO); 
    #endif
    //remeber that received packets are little endian, lsb first
    bool ready_bit = (rx_buffer[3]) & (1<<3); // Read bit at bit 27, last byte 31:24
  
    return ready_bit;
}


void esp_spi_general_write(spi_device_handle_t *etherCat_handle, uint16_t addr,void * buffer, uint16_t len_byte){ //to be used in ESC_READ fot etherCat
    uint8_t * start_addr = (uint8_t *)buffer;
    spi_transaction_t  write_2_reg ={
        .cmd = WRITE,
        .addr = addr,
        .tx_buffer = start_addr,
        .length = len_byte * 8
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(*etherCat_handle,&write_2_reg));
}

void esp_spi_general_read(spi_device_handle_t *etherCat_handle, uint16_t addr,void * buffer, uint16_t len_byte){ //to be used in ESC_READ fot etherCat
    uint8_t * start_addr = (uint8_t *)buffer;
    spi_transaction_t  write_2_reg ={
        .cmd = READ,
        .addr = addr,
        .rx_buffer = start_addr,
        .length = len_byte * 8
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(*etherCat_handle,&write_2_reg));
}



bool init_spi(spi_device_handle_t *etherCat_handle){
    basic_init(etherCat_handle);
    if (read_byte_test(etherCat_handle)) printf("byte_test_successful !  \n");
    if(read_hw_cfg(etherCat_handle)) printf("read_int_sts sucessful !\n");
    return true;
}