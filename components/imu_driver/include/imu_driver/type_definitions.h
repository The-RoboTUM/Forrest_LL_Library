#pragma once

#include <stdint.h>
#include <stdbool.h>

#define ACC_REPORT_SIZE_BTYE 10
#define ACC_Q_POINT 256.0f
#define GYRO_Q_POINT 512.0f
#define SET_FEATURE_SIZE 21

extern const uint8_t set_linear_accelerometer_command[SET_FEATURE_SIZE];

extern const uint8_t set_game_rotvec_command[SET_FEATURE_SIZE];

extern const uint8_t set_angular_vel_comand[SET_FEATURE_SIZE];

typedef struct{
    uint8_t channel;
    uint8_t seq_num;
    uint16_t payload_length;
    bool cont;
} shtp_header_t;


typedef struct __attribute__((packed)){
    float x_acc;
    float y_acc;
    float z_acc;
}  linear_acceleration_t;


typedef struct __attribute__((packed)){
    float x_vel;
    float y_vel;
    float z_vel;
}  angular_vel_t;

typedef struct __attribute__((packed)){
    linear_acceleration_t linear_acc;
    angular_vel_t ang_vel;
} motion_state_t;

typedef struct {
    bool en_motion_state;
} imu_config_t;


typedef enum{
    lsb_len_pos,
    msb_len_pos,
    channel_pos,
    seq_pos
} shtp_packet_pos;


extern linear_acceleration_t latest_acc;
extern angular_vel_t latest_ang_vel;
extern motion_state_t latest_motion_state;