#ifndef FILTER_H
#define FILTER_H

#include <stdint.h>
#include "queue.h"

#define WINDOW_SIZE 5
#define MAD_K 3.0f

#define MIN_THRESHOLD_ADXL 150
#define MIN_THRESHOLD_MPU_ACCEL 15000
#define MIN_THRESHOLD_MPU_ANGL 1000
#define MIN_THRESHOLD_HMC 100

typedef struct {
  queue_t *q_input;
  queue_t *q_output;
} filter_arg_t;

typedef struct {
  int16_t samples[WINDOW_SIZE];
  uint8_t count;
  uint8_t index;
} median_filter_t;

void *filter_thread(void *arg);

#endif
