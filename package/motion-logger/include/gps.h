#ifndef GPS_H
#define GPS_H

#include <stddef.h>
#include "iio_parser.h"

int get_geo(const char *sentence, gps_data_t *data);

#endif
