#ifndef INIT_BUFFER_H
#define INIT_BUFFER_H

#include <stddef.h>
#include "sensor_config.h"

#define PATH_MAX 256
#define IIO_TS_CLOCK "monotonic"

int8_t iio_buffer_init(const char *device, const iio_channel_t *channels, size_t channel_count,
                       const char *frequency, int buffer_length);

int8_t iio_buffer_disable(const char *device);

#endif
