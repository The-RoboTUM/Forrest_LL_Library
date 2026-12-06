#include "imu_driver/type_definitions.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "utypes.h"
#include "tasks.h"
#include "esp_timer.h"
#include "esp_log.h"


_Objects Obj = {0};

#ifdef STATS_VARS
    int64_t ecat_cs_cb_start = {0};
    int64_t ecat_cs_cb_duration = {0};
#endif

void cb_set_outputs(void)
{

    uint32_t received = Obj.ledperiod;

    atomic_store(&led_period, Obj.ledperiod);

    static uint32_t counter = 0;

    if (++counter >= 1000)
    {
        ESP_LOGI("RX_PDO", "Received: %" PRIu32, received);
        counter = 0;
    }
}

void cb_get_inputs(){
    if(xSemaphoreTake(ll_semaphore,portMAX_DELAY) == pdTRUE){
        if(ethercat_stats) ecat_cs_cb_start = esp_timer_get_time();
        Obj.motionstate.linear_acc_x = latest_motion_state.linear_acc.x_acc;
        Obj.motionstate.linear_acc_y = latest_motion_state.linear_acc.y_acc;
        Obj.motionstate.linear_acc_z = latest_motion_state.linear_acc.z_acc;

        Obj.motionstate.ang_vel_x = latest_motion_state.ang_vel.x_vel;
        Obj.motionstate.ang_vel_y = latest_motion_state.ang_vel.y_vel;
        Obj.motionstate.ang_vel_z = latest_motion_state.ang_vel.z_vel;
        if(ethercat_stats) ecat_cs_cb_duration = esp_timer_get_time() - ecat_cs_cb_start;
        xSemaphoreGive(ll_semaphore);
    }
}
