
#ifndef IMU_DATA_H
#define IMU_DATA_H

#include <stdint.h>

/* Six-axis IMU sample */
struct imu_sample
{
    uint32_t sequence;
    uint32_t timestamp_ms;

    /* Accelerometer: milli-g */
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;

    /* Gyroscope: milli-degrees/second */
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
};

#endif
