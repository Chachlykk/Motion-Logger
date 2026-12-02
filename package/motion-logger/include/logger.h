#ifndef LOGGER_H
#define LOGGER_H

#include "init_buffer.h"

#include <stdio.h>
#include <time.h>
#include "queue.h"

#define FLUSH_INTERVAL_MS 2000
#define FSYNC_INTERVAL_S 5
#define FFLUSH_SIZE 8 * 1024

typedef struct {
  FILE *f;
  queue_t *q;
} logger_arg_t;

FILE *create_log_file(const char *directory, const char *type);

void write_csv_header(FILE *csv);

void *logger_thread(void *arg);

#endif
