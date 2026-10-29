#include <stdio.h>
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include <string.h>
#include "imu_driver/type_definitions.h"
#include "imu_driver/packet_decoder.h"
#include "driver/gpio.h"
#include "i2c_utils/i2c_utils.h"

#define  IMU_RESET_PIN 32

#define ADV_CLR_DEBUG
#undef READ_PKT_DEBUG



#define IMU_ADDRESS 0x4A
//#define IMU_ADDRESS 0x4B
#define SHTP_HEADER_LENGTH 4
#define MAX_PAYLOAD_LENGTH 300
#define RECEIVCE_TIMEOUT -1

static const char *TAG = "BNO085";


static gpio_config_t imu_reset_config = {
    .pin_bit_mask  = (1ULL << IMU_RESET_PIN ),
    .mode = GPIO_MODE_OUTPUT,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .intr_type = GPIO_INTR_DISABLE
};


static const i2c_device_config_t bno085_config = {
    .dev_addr_length = I2C_ADDR_BIT_LEN_7,
    .device_address =  IMU_ADDRESS,
    .scl_speed_hz = I2C_FREQ_HZ
};

i2c_master_dev_handle_t bno085_handle = NULL;


void imu_i2C_init(void){
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus_handle, &bno085_config,&bno085_handle));

};


void header_log(shtp_header_t header){
    ESP_LOGI(TAG, "SHTP header:");
    ESP_LOGI(TAG, "  length = %u bytes", header.payload_length);
    ESP_LOGI(TAG, "  channel = %u", header.channel);
    ESP_LOGI(TAG, "  seq = %u", header.seq_num);
    ESP_LOGI(TAG, "  continuation = %s", header.cont ? "true" : "false");
}


shtp_header_t get_shtp_header(uint8_t * header_seg){
    shtp_header_t header = {
        .payload_length =  ((((uint16_t)header_seg[1] << 8) | (header_seg[0]) ) & 0x7FFF) - 4,
        .cont = (header_seg[1] & 0x80) != 0,
        .channel = header_seg[2],
        .seq_num = header_seg[3]
    };
    return header;
}

void read_shtp_header(uint8_t * header_buffer,shtp_header_t * current_header){
    //clear_buffer 
    ESP_ERROR_CHECK(i2c_master_receive(bno085_handle,header_buffer,SHTP_HEADER_LENGTH,RECEIVCE_TIMEOUT));
    
        current_header->channel = header_buffer[channel_pos];
        current_header->seq_num = header_buffer[seq_pos];
        current_header->payload_length = (( (uint16_t)header_buffer[msb_len_pos] << 8 | header_buffer[lsb_len_pos]) & 0x7FFF) - (SHTP_HEADER_LENGTH);
        current_header->cont = (header_buffer[msb_len_pos] & 0x80) !=0;
}

void read_complete_shtp_packet(uint8_t * payload,bool decode){
    uint8_t header_buffer[4];
    shtp_header_t header;
    read_shtp_header(header_buffer,&header);
    uint32_t total_len = header.payload_length + SHTP_HEADER_LENGTH;
    //if(total_len > 0xE)
    if (total_len > MAX_PAYLOAD_LENGTH) {
        ESP_LOGE(TAG, "Packet too large: %lu > %u", total_len, MAX_PAYLOAD_LENGTH);
        ESP_LOG_BUFFER_HEX(TAG,payload,total_len);
        return;
    }

    if (total_len < SHTP_HEADER_LENGTH) {
        ESP_LOGE(TAG, "Invalid packet length: %lu", total_len);
    }

    ESP_ERROR_CHECK(i2c_master_receive(bno085_handle,payload,total_len,RECEIVCE_TIMEOUT));
    if(decode) decode_packet(payload,total_len);
    #ifdef READ_PKT_DEBUG
        ESP_LOG_BUFFER_HEX(TAG,payload,total_len);
        ESP_LOGI(TAG,"Packet length : %lu",total_len);
    #endif
}

bool clear_shtp_adv_packet(void){
    shtp_header_t header =  {0};
    uint8_t temp[MAX_PAYLOAD_LENGTH] = {0};
    bool initialized_flag = false;
    while(!initialized_flag){
        uint8_t code = 0;
        read_complete_shtp_packet(temp,false);
        header = get_shtp_header(temp);
        code = temp[SHTP_HEADER_LENGTH];
        switch (header.channel)
        {
        case 0:
            if(code == 0x1){
                ESP_LOGI(TAG,"Error report : 0x%02X",temp[SHTP_HEADER_LENGTH + 1]);
            }else{
                ESP_LOGI(TAG,"Adverstisement packet consumed");
            }
            break;
        case 1:
            ESP_LOGI(TAG,"Reset response receive 0x%02X",code);
            break;
        case 2:
            if(code == 0xF1){
                ESP_LOGI(TAG,"Initilization report recieve 0x%02X",code);
                initialized_flag = true;
            }
            break;
        default:
            break;
        }
    }
    return initialized_flag;

}

esp_err_t send_feature_command(const uint8_t command[SET_FEATURE_SIZE]){
    esp_err_t err;
    err = i2c_master_transmit(bno085_handle,command,SET_FEATURE_SIZE,RECEIVCE_TIMEOUT);
    return err;
}  


void reset_imu(uint8_t pin){
    gpio_set_level(pin,0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(pin,1);
    vTaskDelay(pdMS_TO_TICKS(500));
}


void bno085_init(imu_config_t *config){
    bool cleared = false;
    
    while(!clear_shtp_adv_packet());
    cleared = true;
    if(cleared){
        if(config->en_motion_state){
            ESP_ERROR_CHECK(send_feature_command(set_linear_accelerometer_command));        
            ESP_ERROR_CHECK(send_feature_command(set_angular_vel_comand));
        }
    }
}

static void wait_for_bno085(void)
{
    esp_err_t err;

    ESP_LOGI(TAG, "Waiting for BNO085 at address 0x%02X...", IMU_ADDRESS);
    while (true) {
        err = i2c_master_probe(
            i2c_bus_handle,
            IMU_ADDRESS,
            300
        );

        if (err == ESP_OK) {
            ESP_LOGI(TAG, "BNO085 detected");
            break;
        }

        ESP_LOGW(TAG, "BNO085 not detected yet: %s", esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(800));
    }
}


void imu_init(imu_config_t * imu_config){
    gpio_config(&imu_reset_config);
    gpio_set_level(IMU_RESET_PIN,1); //defauly high
    imu_i2C_init();
    reset_imu(IMU_RESET_PIN);
    wait_for_bno085();
    bno085_init(imu_config);
    vTaskDelay(pdMS_TO_TICKS(100));
}  


// void app_main(void)
// {
    
//     uint8_t payload[MAX_PAYLOAD_LENGTH] = {0};
//     imu_config_t imu_config = {
//         .en_motion_state = true
//     };
//     gpio_config(&imu_reset_config);
//     gpio_set_level(IMU_RESET_PIN,1);
//     imu_i2C_init();
//     reset_imu(IMU_RESET_PIN);
//     wait_for_bno085();
//     bno085_init(&imu_config);
//     vTaskDelay(pdMS_TO_TICKS(500));
//     while (1)
//     {   
//         read_complete_shtp_packet(payload,true);

//     }


// }

