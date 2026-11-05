#include "ecat_app.h"
#include <stdio.h>
#include "driver/spi_master.h"
#include "spi_interface.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "soes_includes.h"
#include "driver/gpio.h"


bool read_debug = false;
bool write_debug = false;



void ESC_read (uint16_t address, void *buf, uint16_t len){
    uint8_t * data = (uint8_t*) buf;
    if(read_debug) ESP_LOGI("ESC_READ",
             "address=0x%04X len=%u",
             address,
             len);

    if (len == 0)
    {
        ESP_LOGE("ESC_READ",
                 "INVALID ZERO-LENGTH READ at 0x%04X",
                 address);
        return;
    }
    if(IS_INDR_CSR_ADDRESS(address)){
        while(len > 0){
            uint16_t chunk ;
            if (len >= 4 && address % 4 == 0) {
                chunk = 4;
            }
            else if (len >= 2 && address % 2 == 0) { //read page 218 LAN9252 data sheet, 12.13.4
                chunk = 2;
            }
            else {
                chunk = 1;
            }
                        
            uint32_t command = (1UL <<INDR_CSR_CSR_BUSY) | (1UL << INDR_CSR_R_W_BIT) | (chunk << INDR_CSR_CSR_SIZE) | address;
            if(read_debug) ESP_LOG_BUFFER_HEXDUMP("ESC_READ_COMMAND",&command,sizeof(command),0);
            uint32_t status = 0;
            esp_spi_general_write(&etherCat_global_handle,ECAT_CSR_CMD_ADDR,&command,sizeof(command));

            esp_spi_general_read(&etherCat_global_handle,ECAT_CSR_CMD_ADDR,&status,sizeof(status));

            if(read_debug) ESP_LOG_BUFFER_HEXDUMP("ECAT_CSR_CMD_ADDR_POST_COMMAND",&status,sizeof(status),0);
        
            bool CSR_busy_flag = 1;
            while(CSR_busy_flag){
                if(read_debug)ESP_LOGI("ESC_READ",
                "address=0x%04X len=%u",
                address,
                chunk);

                if (len == 0)
                {
                    ESP_LOGE("ESC_READ",
                            "INVALID ZERO-LENGTH READ at 0x%04X",
                            address);
                    return;
                }
                esp_spi_general_read(&etherCat_global_handle,ECAT_CSR_CMD_ADDR,&status,sizeof(status));
                if(read_debug) ESP_LOG_BUFFER_HEXDUMP("ECAT_CSR_CMD_ADDR",&status,sizeof(status),0);
                CSR_busy_flag = ( (status & (1UL <<INDR_CSR_CSR_BUSY)) != 0); //1 is busy, 0 is data ready
            }
            esp_spi_general_read(&etherCat_global_handle,ECAT_CSR_DATA,data,chunk);
            len -=chunk;
            data += chunk;
            address += chunk;
        }
    }else if(IS_IN_PDRAM(address)){
        if(read_debug) ESP_LOGI("PRAM_READ",
         "Address=0x%04X Length=%u",
         address, len);
        
        
        uint8_t offset = address & 0x03; //get the offset of the bits for dword alignment
        uint16_t required_dwords =
        (offset + (uint32_t)len + 3) / 4;

        uint32_t status = 0;
        do{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_CMD,&status,sizeof(status));
        }while( (status & (1UL << PRAM_READ_BUSY)) != 0);

        //load len and addr to be read from
        uint32_t len_add = (len << 16UL) | (address);
        esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_RD_ADDR_LEN,&len_add,sizeof(len_add));

        //start reading
        uint32_t read_cmd = (1<<PRAM_READ_BUSY);
        esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_RD_CMD,&read_cmd,sizeof(read_cmd));

        do{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_CMD,&status,sizeof(status));
        }while( (!(status&(1UL)) || (((status>>8) & 0x1F) < required_dwords)));
         uint8_t ending_offset = (len + address) & 0x03;
        uint8_t DWORD[4] = {0};
        uint16_t first_bytes = 4 - offset;
        if( (offset + len) > 4){
            uint16_t middle_len = 0;
            //handle first byte
            if (first_bytes > len) {
                first_bytes = len;
            }
            
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_DATA,DWORD,sizeof(DWORD));
            memcpy(data,DWORD + offset,first_bytes);

            //handle middle aligned DWORDS
            middle_len = len -first_bytes - ending_offset;
            // if(middle_len > 0){
            //     esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_DATA,(data +first_bytes),middle_len);
            // }
            if (middle_len > 0) {
                for (uint16_t i = 0; i < middle_len; i += 4) {
                    esp_spi_general_read(
                        &etherCat_global_handle,
                        ECAT_PRAM_RD_DATA,
                        data + first_bytes + i,
                        4
                    );
                }
            }

            //handle final DWORD
            if(ending_offset > 0){
                esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_DATA,DWORD,sizeof(DWORD));
                memcpy(data + first_bytes + middle_len,DWORD,ending_offset);
            }
        }else{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_DATA,DWORD,sizeof(DWORD));
            memcpy(data,DWORD + offset,len);
        }
    
        do{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_RD_CMD,&status,sizeof(status));
        }while( (status & (1UL << PRAM_READ_BUSY)) != 0);
    }else{
        ESP_LOGE("ERROR","INVALID ADDRESS 0x%x",address);
    }
        
}



void ESC_write(uint16_t address, void *buf, uint16_t len){ //len in bytes
    uint8_t * data  = (uint8_t *) buf; //casts to a byte type to allow pointer arith
    if(IS_INDR_CSR_ADDRESS(address)){
        while (len > 0)
        {
            uint16_t chunk;
            if(len >= 4 && address % 4 == 0){
                chunk = 4;
            }else if (len>=2 && address %2 ==0){
                chunk = 2;
            }else{
                chunk = 1;
            }
            //load_CSR_DATA
            uint32_t write_data = 0;

            memcpy(&write_data, data, chunk);

            ESP_LOG_BUFFER_HEXDUMP("WRITE_CMD", &write_data, sizeof(write_data), 0);

            esp_spi_general_write(
                &etherCat_global_handle,
                ECAT_CSR_DATA,
                &write_data,
                sizeof(write_data)
            );
            uint32_t command = (1UL <<INDR_CSR_CSR_BUSY) | (0UL << INDR_CSR_R_W_BIT) | (chunk << INDR_CSR_CSR_SIZE) | address;
            esp_spi_general_write(&etherCat_global_handle,ECAT_CSR_CMD_ADDR,&command,sizeof(command));
            uint32_t status = 0;
            bool CSR_busy_flag = true;
            while (CSR_busy_flag){
                esp_spi_general_read(&etherCat_global_handle,ECAT_CSR_CMD_ADDR,&status,sizeof(status)); //wait till transaction is complete
                CSR_busy_flag = ((status & (1UL << INDR_CSR_CSR_BUSY)) != 0);
            }

            len-=chunk;
            data+=chunk;
            address +=chunk;
        }
        
    }else if (IS_IN_PDRAM(address)){
        if(len <= 0){
            ESP_LOGE("PRAM","INVALID LEN OF %d",len);
            return;
        }
        if(write_debug) ESP_LOGI("PRAM_WRITE",
                "Address=0x%04X Length=%u",
                address, len);

        if(write_debug) ESP_LOG_BUFFER_HEXDUMP(
            "PRAM_WRITE_DATA",
            buf,
            len,
            ESP_LOG_WARN
        );

        uint32_t write_status = 0;
        do{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_WR_CMD,&write_status,sizeof(write_status));
            if(write_debug) ESP_LOG_BUFFER_HEXDUMP("INITIAL_CHECK",&write_status,sizeof(write_status),0);
        }while( (write_status & (1UL << PRAM_WRITE_BUSY))!= 0); //see if not busy

        uint32_t meta_data  = (len << PRAM_WRITE_LEN) | (address);
        esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_WR_ADDR_LEN,&meta_data,sizeof(meta_data)); //load length and PRAM start address
        uint32_t write_cmd = (1UL << PRAM_WRITE_BUSY);
        esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_WR_CMD,&write_cmd,sizeof(write_cmd)); // start transaction

        do{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_WR_CMD,&write_status,sizeof(write_status));
            if(write_debug) ESP_LOG_BUFFER_HEXDUMP("PRE_PRAM_WRITE",&write_status,sizeof(write_status),0);
        }while ( !(write_status & (1 <<PRAM_WRITE_AVAIL)) 
                ||  (((write_status & PRAM_WRITE_AVAIL_CNT_MASK) >>8)*4< len));
        
        uint8_t offset = address & 0x03;
        uint8_t ending_pos = (address + len )& 0x03;
        uint16_t first_bytes = 4 - offset;
        uint8_t DWORD[4] = {0};
        uint16_t middle_bytes = 0;
        if((offset + len) >4){
            memcpy(DWORD + offset,data,first_bytes);
            esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_WR_DATA,DWORD,sizeof(DWORD));
            middle_bytes = len - first_bytes - ending_pos;
            // if(middle_bytes > 0){
            //     esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_WR_DATA,data + first_bytes,middle_bytes);
            // }
            if (middle_bytes > 0) {
                for (uint16_t i = 0; i < middle_bytes; i += 4) {
                    esp_spi_general_write(
                        &etherCat_global_handle,
                        ECAT_PRAM_WR_DATA,
                        data + first_bytes + i,
                        4
                    );
                }
            }
            if(ending_pos > 0){
                memcpy(DWORD,data + first_bytes + middle_bytes,ending_pos);
                esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_WR_DATA,DWORD,sizeof(DWORD));
            }
        }else if((offset + len) <= 4){
            memset(DWORD, 0, sizeof(DWORD));
            memcpy(DWORD + offset,data,len);
            esp_spi_general_write(&etherCat_global_handle,ECAT_PRAM_WR_DATA,DWORD,sizeof(DWORD));
        }
        do{
            esp_spi_general_read(&etherCat_global_handle,ECAT_PRAM_WR_CMD,&write_status,sizeof(write_status));
            if(write_debug) ESP_LOG_BUFFER_HEXDUMP("WAIT_FOR_COMPLETETION",&write_status,sizeof(write_status),0);
        }while( (write_status & (1UL << PRAM_WRITE_BUSY))!= 0); //see if not busy
        if(write_debug) ESP_LOGI("PRAM","WRITE COMPLETED");
    }else{
        ESP_LOGE("ERROR","INVALID ADDRESS 0x%x",address);
    }
}


void esc_hard_reset(void){
    gpio_set_direction(17,GPIO_MODE_OUTPUT);
    gpio_set_level(17,0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(17,1);
    vTaskDelay(pdMS_TO_TICKS(100));   
}


void ESC_reset(void){
    esc_hard_reset();
    ESP_LOGW("DEBUG","POST RESET");
    uint16_t al_status = 0;
    ESC_read(AL_STATUS_REGISTER, &al_status, sizeof(al_status));
    ESP_LOGW("AL_STATUS","0x%04X",al_status);
}

void ESC_init(const esc_cfg_t *cfg)
{
    (void)cfg;
    basic_init(&etherCat_global_handle);
    esc_hard_reset();
    bool byte_test_ok = read_byte_test(&etherCat_global_handle);
    bool hw_cfg_ok = read_hw_cfg(&etherCat_global_handle);
    if(byte_test_ok) ESP_LOGI("ECAT_INIT","BYTE TEST PASSED");
    while (!hw_cfg_ok)
    {
      
      hw_cfg_ok = read_hw_cfg(&etherCat_global_handle);
      ESP_LOGW("ECAT_INIT","Waiting for LAN to becomde ready ...");
    }
    if(hw_cfg_ok) ESP_LOGI("ECAT_INTI","HW_CFG TEST PASSED!");
}

void ESC_ALevent(void)
{
    uint32_t event = 0;

    ESC_read(
        ESCREG_ALEVENT,  // 0x0220
        &event,
        sizeof(event)
    );

    ESCvar.ALevent = etohl(event);
}



