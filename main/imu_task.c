#include "tasks.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "imu_driver/imu_interface.h"
#include "esp_log.h"
#include "esp_timer.h"


char * IMU_TAG = "IMU TASK";

motion_state_t latest_motion_state = {0};

void imu_task(void * params){
    uint8_t * payload = (uint8_t *)(params);
    const TickType_t period = pdMS_TO_TICKS(200); // 100 Hz
    TickType_t last_wake_time = xTaskGetTickCount();
    #ifdef STATS_VARS
    int64_t  start_time = {0};
    int64_t total_duration = {0};
    #endif
    while (1)
    {   
        if(imu_stats) start_time = esp_timer_get_time();
        read_complete_shtp_packet(payload,true);
        if(imu_stats) {
            total_duration = esp_timer_get_time() - start_time;
            ESP_LOGI(IMU_TAG, COLOR_CYAN"Execution time %lld" COLOR_RESET,total_duration);
        }
        vTaskDelayUntil(&last_wake_time,period);
    }
}
