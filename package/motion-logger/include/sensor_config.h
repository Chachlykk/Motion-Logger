#ifndef SENSOR_CONFIG_H
#define SENSOR_CONFIG_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define IIO_MAX_CHANNELS 8
#define SENSOR_COUNT 4
#define IIO_BUFFER_LENGTH 12

#define SCALE_IN_ACCEL_ADXL 0.038312
#define SCALE_IN_ACCEL_MPU 0.000598
#define SCALE_IN_ANGLVEL_MPU 0.001064724
#define SCALE_IN_MAGN_HMC 0.0007692
#define SCALE_IN_PRESSURE_BMP 0.001

typedef enum { ADXL345, MPU6050, BMP180, HMC5843, NEO6M } sensor_name_t;

typedef struct {
  const char *name;
  unsigned int storage_bits;
  unsigned int real_bits;

  double scale;

  bool is_signed;
  bool is_be;

} iio_channel_t;

typedef struct {
  const char *name;
  const iio_channel_t *channels;
  const char *freq;
  size_t channel_count;
} sensor_config_t;

typedef struct {
  int16_t in_accel_x;
  int16_t in_accel_y;
  int16_t in_accel_z;
  int16_t in_temp;
  int16_t in_anglvel_x;
  int16_t in_anglvel_y;
  int16_t in_anglvel_z;
  int64_t in_timestamp;

} mpu_data_t;

typedef struct {
  int16_t in_accel_x;
  int16_t in_accel_y;
  int16_t in_accel_z;
  int64_t in_timestamp;
} adxl_data_t;

typedef struct {
  uint32_t in_pressure;
  int32_t in_temp;
  int64_t in_timestamp;

} bmp_data_t;

typedef struct {
  int16_t in_magn_x;
  int16_t in_magn_y;
  int16_t in_magn_z;
  int64_t in_timestamp;

} hmc_data_t;

typedef struct {
  double latitude;
  double longitude;
  int64_t in_timestamp;
} gps_data_t;

extern const sensor_config_t sensors[];

void init_sensors(void);

#endif
