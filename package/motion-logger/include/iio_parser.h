#ifndef IIO_PARSER_H
#define IIO_PARSER_H

#include "sensor_config.h"

#include <stddef.h>
#include <stdint.h>

typedef struct {
  size_t offset;
  size_t size;
} iio_channel_layout_t;

typedef struct {
  iio_channel_layout_t channels[IIO_MAX_CHANNELS];
  size_t channel_count;
  size_t scan_size;
} iio_device_layout_t;

void iio_parse_data(const uint8_t *buffer, const sensor_config_t *sensor, void *device_data);

#endif
