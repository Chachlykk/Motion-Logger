#include "logger.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include "queue.h"
#include "sensor_config.h"
#include "iio_parser.h"

FILE *create_log_file(const char *directory, const char *type)
{
  time_t now = time(NULL);
  struct tm *local = localtime(&now);

  if (local == NULL)
    return NULL;

  char filename[256];

  if (snprintf(filename, sizeof(filename), "%s/%04d-%02d-%02d_%02d-%02d-%02d.%s", directory,
               local->tm_year + 1900, local->tm_mon + 1, local->tm_mday, local->tm_hour,
               local->tm_min, local->tm_sec, type) >= (int)sizeof(filename))
    return NULL;

  FILE *f = fopen(filename, "a");
  if (f)
    setvbuf(f, NULL, _IOFBF, FFLUSH_SIZE);
  return f;
}

void write_csv_header(FILE *csv)
{
  fprintf(csv, "timestamp,sensor,data\n"
               ",MPU,accel_x accel_y accel_z [m/s^2] anglvel_x anglvel_y anglvel_z [rad/s]\n"
               ",ADXL,accel_x accel_y accel_z [m/s^2]\n"
               ",HMC,magn_x magn_y,magn_z [G]\n"
               ",BMP,pressure kPa\n"
               ",GPS,latitude longitude [°]\n");
  fflush(csv);
}

static void write_raw(FILE *out, queue_item_t *s)
{
  switch (s->type) {
  case (ADXL345): {
    adxl_data_t *d = s->device_data;
    fprintf(out, "%ld,ADXL,%.3f %.3f %.3f\n", d->in_timestamp, d->in_accel_x * SCALE_IN_ACCEL_ADXL,
            d->in_accel_y * SCALE_IN_ACCEL_ADXL, d->in_accel_z * SCALE_IN_ACCEL_ADXL);
    break;
  }
  case (MPU6050): {
    mpu_data_t *d = s->device_data;
    fprintf(out, "%ld,MPU,%.3f %.3f %.3f %.4f %.4f %.4f\n", d->in_timestamp,
            d->in_accel_x * SCALE_IN_ACCEL_MPU, d->in_accel_y * SCALE_IN_ACCEL_MPU,
            d->in_accel_z * SCALE_IN_ACCEL_MPU, d->in_anglvel_x * SCALE_IN_ANGLVEL_MPU,
            d->in_anglvel_y * SCALE_IN_ANGLVEL_MPU, d->in_anglvel_z * SCALE_IN_ANGLVEL_MPU);
    break;
  }
  case (BMP180): {
    bmp_data_t *d = s->device_data;
    fprintf(out, "%ld,BMP,%.3f\n", d->in_timestamp, d->in_pressure * SCALE_IN_PRESSURE_BMP);
    break;
  }
  case (HMC5843): {
    hmc_data_t *d = s->device_data;
    fprintf(out, "%ld,HMC,%f %f %f\n", d->in_timestamp, d->in_magn_x * SCALE_IN_MAGN_HMC,
            d->in_magn_y * SCALE_IN_MAGN_HMC, d->in_magn_z * SCALE_IN_MAGN_HMC);
    break;
  }
  case (NEO6M): {
    gps_data_t *d = s->device_data;
    fprintf(out, "%ld,GPS,%f %f\n", d->in_timestamp, d->latitude, d->longitude);
    break;
  }
  }
}

void *logger_thread(void *arg)
{
  logger_arg_t *la = arg;
  queue_t *q = la->q;
  FILE *out = la->f;
  queue_item_t s;
  time_t last_sync = time(NULL);

  while (1) {
    int r = q_pop_timed(q, &s, FLUSH_INTERVAL_MS);
    if (r == 0)
      break;

    if (r == 1) {
      write_raw(out, &s);
      free(s.device_data);
    }

    time_t now = time(NULL);
    if (r == -1 || now - last_sync >= FSYNC_INTERVAL_S) {
      fflush(out);
      if (now - last_sync >= FSYNC_INTERVAL_S) {
        fsync(fileno(out));
        last_sync = now;
      }
    }
  }

  fflush(out);
  fsync(fileno(out));
  return NULL;
}
