#include <stdint.h>
#include "imu_driver/type_definitions.h"
#include "imu_driver/packet_decoder.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "tasks.h"
#include "esp_timer.h"
#include "esp_log.h"

// #define ACC_DEBUG
// #define GYRO_DEBUG

#undef ACC_DEBUG
#undef GRYO_DEBUG

#ifdef STATS_VARS
int64_t cs_start = {0};
int64_t cs_duration = {0};
#endif
void log_linear_acceleration(const linear_acceleration_t *acc)
{
    ESP_LOGI("ACC", "x: %.3f m/s^2, y: %.3f m/s^2, z: %.3f m/s^2",
             acc->x_acc,
             acc->y_acc,
             acc->z_acc);
}

void log_angular_velocity(const angular_vel_t *vel)
{
    ESP_LOGI("ANG_VEL", "x: %.3f rad/s, y: %.3f rad/s, z: %.3f rad/s",
             vel->x_vel,
             vel->y_vel,
             vel->z_vel);
}

motion_state_t decode_packet(uint8_t * packet,int total_len){ //potentially unsafe, need to add more checks to ensure correct data i sbeing read
    int16_t raw_x_acc =0;
    int16_t raw_y_acc =0;
    int16_t raw_z_acc =0;

    int16_t raw_x_vel = 0;
    int16_t raw_y_vel =0 ;
    int16_t raw_z_vel  = 0;

    bool acc_ready_flag = false;
    bool vel_ready_flag = false;
    for(int i = 0;i<total_len;++i){
        switch (packet[i])
        {
        case 0x04:
            raw_x_acc = packet[i + 4] | (packet[i + 5] << 8);
            raw_y_acc = packet[i+6] | (packet[i+7] << 8);
            raw_z_acc = packet[i+8] | (packet[i+9] <<8);
            latest_acc.x_acc = raw_x_acc/ACC_Q_POINT;
            latest_acc.y_acc = raw_y_acc/ACC_Q_POINT;
            latest_acc.z_acc = raw_z_acc/ACC_Q_POINT;
            acc_ready_flag = true;
            #ifdef ACC_DEBUG
                log_linear_acceleration(&latest_acc);
            #endif
            i += 9;            
            break;
        case 0x02:
            raw_x_vel = packet[i + 4] | (packet[i + 5] << 8);
            raw_y_vel = packet[i+6] | (packet[i+7] << 8);
            raw_z_vel = packet[i+8] | (packet[i+9] <<8);
            latest_ang_vel.x_vel = raw_x_vel/GYRO_Q_POINT;
            latest_ang_vel.y_vel = raw_y_vel/GYRO_Q_POINT;
            latest_ang_vel.z_vel = raw_z_vel/GYRO_Q_POINT;
            i+=9;
            vel_ready_flag = true;
            #ifdef GYRO_DEBUG
                log_angular_velocity(&latest_ang_vel);
            #endif
            break;
        default:
            if(acc_ready_flag || vel_ready_flag){
                if(xSemaphoreTake(ll_semaphore,portMAX_DELAY) == pdTRUE){
                    if(imu_stats) cs_start = esp_timer_get_time();
                    latest_motion_state.linear_acc = latest_acc;
                    latest_motion_state.ang_vel = latest_ang_vel;
                    if(imu_stats){
                        cs_duration = esp_timer_get_time() - cs_start;
                        ESP_LOGI("IMU TASK",COLOR_CYAN "Critical section : %lld",cs_duration);
                    }
                    xSemaphoreGive(ll_semaphore);
                }
                return latest_motion_state;
            }
            break;
        }
    }
    motion_state_t empty = {
        .linear_acc = {0xFFFF,0XFFFF,0xFFFF},
        .ang_vel = {0xFFFF,0xFFFF,0xFFFF}
    };
    return empty;
}