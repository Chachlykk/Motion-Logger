#include "filter.h"

#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

#include "iio_parser.h"

static median_filter_t in_accel_adxl[3] = {0};
static median_filter_t in_accel_mpu[3] = {0};
static median_filter_t in_anglvel[3] = {0};
static median_filter_t in_magn[3] = {0};

static void filter_device_data(queue_t *q, queue_item_t s);
static double median(int16_t *values, int16_t n);
static uint8_t median_filter(median_filter_t *filter, int16_t value, int16_t min_threshold);
static void median_filter_update(median_filter_t *filter, float value);
static uint8_t is_data_valid(median_filter_t *filters, int16_t *values, int16_t min_threshold);

void *filter_thread(void *arg)
{
  filter_arg_t *la = arg;
  queue_t *q_input = la->q_input;
  queue_t *q_output = la->q_output;

  queue_item_t s;

  while (1) {
    int r = q_pop_timed(q_input, &s, -1);
    if (r == 0)
      break;
    if (r == 1)
      filter_device_data(q_output, s);
  }
  return NULL;
}

static void filter_device_data(queue_t *q, queue_item_t s)
{
  uint8_t valid = 0;
  switch (s.type) {
  case (ADXL345): {
    adxl_data_t *d = s.device_data;
    int16_t values[3] = {d->in_accel_x, d->in_accel_y, d->in_accel_z};
    if (is_data_valid(in_accel_adxl, values, MIN_THRESHOLD_ADXL))
      valid = 1;

    for (int i = 0; i < 3; i++)
      median_filter_update(&in_accel_adxl[i], values[i]);

    if (valid) {
      q_push(q, s);
    } else
      free(s.device_data);

    break;
  }

  case (MPU6050): {
    mpu_data_t *d = s.device_data;
    int16_t values_accel[3] = {d->in_accel_x, d->in_accel_y, d->in_accel_z};
    int16_t values_anglvel[3] = {d->in_anglvel_x, d->in_anglvel_y, d->in_anglvel_z};

    if (is_data_valid(in_accel_mpu, values_accel, MIN_THRESHOLD_MPU_ACCEL) &&
        is_data_valid(in_anglvel, values_anglvel, MIN_THRESHOLD_MPU_ANGL))
      valid = 1;

    for (int i = 0; i < 3; i++) {
      median_filter_update(&in_accel_mpu[i], values_accel[i]);
      median_filter_update(&in_anglvel[i], values_anglvel[i]);
    }
    if (valid) {
      q_push(q, s);
    } else
      free(s.device_data);
    break;
  }

  case (HMC5843): {
    hmc_data_t *d = s.device_data;
    int16_t values[3] = {d->in_magn_x, d->in_magn_y, d->in_magn_z};
    if (is_data_valid(in_magn, values, MIN_THRESHOLD_HMC))
      valid = 1;

    for (int i = 0; i < 3; i++)
      median_filter_update(&in_magn[i], values[i]);

    if (valid) {
      q_push(q, s);
    } else
      free(s.device_data);
    break;
  }

  default: {
    q_push(q, s);
    break;
  }
  }
}

static double median(int16_t *values, int16_t n)
{
  int16_t sorted[WINDOW_SIZE];

  memcpy(sorted, values, n * sizeof(int16_t));

  for (int i = 0; i < n - 1; i++) {
    for (int j = i + 1; j < n; j++) {
      if (sorted[i] > sorted[j]) {
        int16_t tmp = sorted[i];
        sorted[i] = sorted[j];
        sorted[j] = tmp;
      }
    }
  }

  return (n % 2) ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2;
}

static uint8_t median_filter(median_filter_t *filter, int16_t value, int16_t min_threshold)
{
  if (filter->count < WINDOW_SIZE)
    return 1;

  float med = median(filter->samples, WINDOW_SIZE);

  int16_t deviations[WINDOW_SIZE];

  for (int i = 0; i < WINDOW_SIZE; i++)
    deviations[i] = fabsf(filter->samples[i] - med);

  float mad = median(deviations, WINDOW_SIZE);

  float threshold = fmaxf(MAD_K * 1.4826f * mad, min_threshold);

  return fabsf(value - med) <= threshold;
}

static void median_filter_update(median_filter_t *filter, float value)
{
  filter->samples[filter->index] = value;
  filter->index = (filter->index + 1) % WINDOW_SIZE;

  if (filter->count < WINDOW_SIZE)
    filter->count++;
}

static uint8_t is_data_valid(median_filter_t *filters, int16_t *values, int16_t min_threshold)
{
  uint8_t data_valid = 1;
  for (int i = 0; i < 3; i++) {
    if (!median_filter(&filters[i], values[i], min_threshold)) {
      data_valid = 0;
      break;
    }
  }
  return data_valid;
}
