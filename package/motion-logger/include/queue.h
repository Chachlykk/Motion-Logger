#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "sensor_config.h"

#define Q_SIZE 128

typedef struct {
  void *device_data;
  sensor_name_t type;
} queue_item_t;

typedef struct {
  queue_item_t items[Q_SIZE];
  size_t head, tail, count;
  uint8_t closed;
  pthread_mutex_t lock;
  pthread_cond_t not_empty;
} queue_t;

void q_init(queue_t *q);

void q_push(queue_t *q, queue_item_t s);

int8_t q_pop_timed(queue_t *q, queue_item_t *s, int timeout_ms);

void q_close(queue_t *q);

void q_destroy(queue_t *q);

#endif
