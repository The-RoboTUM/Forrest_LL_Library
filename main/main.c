#include "ecat_app.h"
#include "soes_includes.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "utypes.h"
#include "imu_driver/imu_interface.h"
#include "i2c_utils/i2c_utils.h"
#include "tasks.h"
#include "encoder_driver.h"



SemaphoreHandle_t ll_semaphore = NULL;

motion_state_t latest_motion_state = {
    .linear_acc = {1,2,3},
    .ang_vel = {3,4,5}
};

bool imu_stats = true;
bool ethercat_stats = false;


void app_main(void){
    ll_semaphore = xSemaphoreCreateMutex();
    xSemaphoreGive(ll_semaphore);
    uint8_t payload[300] = {0};
    imu_config_t motion_state_config = {
        .en_motion_state = true
    };
    led_init();
    esc_cfg_t default_config = {0};
    default_config.watchdog_cnt = INT_FAST32_MAX; //ESSESNTIALLY DISABLES WATCHDOG, PLEASE ENABLE LATER FOR SAFETY OR USE HW SM watchdog from SOEM
    i2c_init();
    //imu_init(&motion_state_config);
    ecat_slv_init(&default_config);

    xTaskCreatePinnedToCore(
        etherCat_task,
        "ECAT TASK",
        4096,
        NULL,
        2,
        NULL,
        0
    );

    xTaskCreatePinnedToCore(
        led_task,
        "LED TASK",
        2048,
        NULL,
        1,
        NULL,
        0
    );

    /*xTaskCreatePinnedToCore(
        imu_task,
        "IMU TASK",
        4096,
        payload,
        1,
        NULL,
        0
    );*/

}


// void app_main(void){
//     i2c_init();
//     encoder_init();
//     config_RAW_ANGLE();
//     while (1)
//     {   
     
//         uint16_t val  = read_RAW_ANGLE();
//         printf("Raw angle %d\n",(uint16_t) val);
       
//     }
// }