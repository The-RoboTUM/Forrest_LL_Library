#include "tasks.h"
#include "soes_includes.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "ecat_app.h"


char * ECAT_TAG = "ECAT TASK";

void etherCat_task(void * params){
    const TickType_t period = pdMS_TO_TICKS(100);
    TickType_t last_wake_time = xTaskGetTickCount();
    #ifdef STATS_VARS
        int64_t start_time = {0};
        int64_t duration = {0};
    #endif
    while (1)
    {   
        if(ethercat_stats) start_time = esp_timer_get_time();
        ESC_ALevent();
        ecat_slv();
        if(ethercat_stats){
            duration = esp_timer_get_time() - start_time;
            ESP_LOGI(ECAT_TAG,COLOR_BLUE "Execution time %lld" COLOR_RESET,duration);
            ESP_LOGI(ECAT_TAG,COLOR_BLUE "Critical section %lld" COLOR_RESET,ecat_cs_cb_duration);
        }
        xTaskDelayUntil(&last_wake_time,period);
    }
}