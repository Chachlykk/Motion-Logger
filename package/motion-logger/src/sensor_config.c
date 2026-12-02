#include "sensor_config.h"

#include <stdio.h>
#include "init_buffer.h"

#define SENSOR_PATH "/dev/motion/"
#define MPU6050_FREQUENCY "100"
#define HMC5843_FREQUENCY NULL
#define ADXL345_FREQUENCY NULL
#define BMP180_FREQUENCY NULL

#define IIO_LE false
#define IIO_BE true

#define IIO_SIGNED true
#define IIO_UNSIGNED false

static const iio_channel_t adxl_channels[] = {
    {"in_accel_x", 16, 13, SCALE_IN_ACCEL_ADXL, IIO_SIGNED, IIO_LE},
    {"in_accel_y", 16, 13, SCALE_IN_ACCEL_ADXL, IIO_SIGNED, IIO_LE},
    {"in_accel_z", 16, 13, SCALE_IN_ACCEL_ADXL, IIO_SIGNED, IIO_LE},
    {"in_timestamp", 64, 64, 1, IIO_SIGNED, IIO_LE}};

static const iio_channel_t mpu_channels[] = {
    {"in_accel_x", 16, 16, SCALE_IN_ACCEL_MPU, IIO_SIGNED, IIO_BE},
    {"in_accel_y", 16, 16, SCALE_IN_ACCEL_MPU, IIO_SIGNED, IIO_BE},
    {"in_accel_z", 16, 16, SCALE_IN_ACCEL_MPU, IIO_SIGNED, IIO_BE},
    {"in_temp", 16, 16, 1, IIO_SIGNED, IIO_BE},
    {"in_anglvel_x", 16, 16, SCALE_IN_ANGLVEL_MPU, IIO_SIGNED, IIO_BE},
    {"in_anglvel_y", 16, 16, SCALE_IN_ANGLVEL_MPU, IIO_SIGNED, IIO_BE},
    {"in_anglvel_z", 16, 16, SCALE_IN_ANGLVEL_MPU, IIO_SIGNED, IIO_BE},
    {"in_timestamp", 64, 64, 1, IIO_SIGNED, IIO_LE}};

static const iio_channel_t bmp_channels[] = {
    {"in_pressure", 32, 32, SCALE_IN_PRESSURE_BMP, IIO_UNSIGNED, IIO_LE},
    {"in_temp", 32, 32, 1, IIO_SIGNED, IIO_LE},
    {"in_timestamp", 64, 64, 1, IIO_SIGNED, IIO_LE}};

static const iio_channel_t hmc_channels[] = {
    {"in_magn_x", 16, 16, SCALE_IN_MAGN_HMC, IIO_SIGNED, IIO_BE},
    {"in_magn_y", 16, 16, SCALE_IN_MAGN_HMC, IIO_SIGNED, IIO_BE},
    {"in_magn_z", 16, 16, SCALE_IN_MAGN_HMC, IIO_SIGNED, IIO_BE},
    {"in_timestamp", 64, 64, 1, IIO_SIGNED, IIO_LE}};

const sensor_config_t sensors[] = {{
                                       SENSOR_PATH "adxl345",
                                       adxl_channels,
                                       ADXL345_FREQUENCY,
                                       sizeof(adxl_channels) / sizeof(adxl_channels[0]),
                                   },
                                   {
                                       SENSOR_PATH "mpu6050",
                                       mpu_channels,
                                       MPU6050_FREQUENCY,
                                       sizeof(mpu_channels) / sizeof(mpu_channels[0]),

                                   },
                                   {
                                       SENSOR_PATH "bmp180",
                                       bmp_channels,
                                       BMP180_FREQUENCY,
                                       sizeof(bmp_channels) / sizeof(bmp_channels[0]),
                                   },
                                   {
                                       SENSOR_PATH "hmc5843",
                                       hmc_channels,
                                       HMC5843_FREQUENCY,
                                       sizeof(hmc_channels) / sizeof(hmc_channels[0]),
                                   }};

void init_sensors(void)
{
  for (size_t i = 0; i < SENSOR_COUNT; i++) {
    if (iio_buffer_init(sensors[i].name, sensors[i].channels, sensors[i].channel_count,
                        sensors[i].freq, IIO_BUFFER_LENGTH) < 0)
      fprintf(stderr, "Sensor %zu buffer init failed\n", i);
  }
}
