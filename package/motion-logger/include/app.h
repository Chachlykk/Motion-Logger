#ifndef APP_H
#define APP_H

#include <pthread.h>
#include <stdint.h>
#include "queue.h"
#include "logger.h"
#include "filter.h"

#define THREAD_COUNT 4
#define PRODUCERS_COUNT 2
typedef enum { MAIN_ACQUISITION, GPS_ACQUISITION, LOGGER, FILTER } threads_index_t;

typedef void *(*threads_fn)(void *);

typedef struct {
  queue_t queue_acquisition;
  queue_t queue_filter;
  logger_arg_t logger_arg;
  filter_arg_t filter_arg;
  pthread_t threads[THREAD_COUNT];
  uint8_t started[THREAD_COUNT];
} app_t;

void app_init(app_t *app, FILE *csv);

int8_t app_start_threads(app_t *app);

void app_shutdown(app_t *app, FILE *csv);

#endif
