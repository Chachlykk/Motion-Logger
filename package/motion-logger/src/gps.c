#include "gps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double nmea_to_decimal(const char *value, char direction)
{
  double coordinate = strtod(value, NULL);

  int degrees = (int)(coordinate / 100.0);
  double minutes = coordinate - degrees * 100.0;

  double result = degrees + minutes / 60.0;

  if (direction == 'S' || direction == 'W')
    result = -result;

  return result;
}

int get_geo(const char *sentence, gps_data_t *data)
{
  if (!sentence || !data)
    return -1;

  const char *rmc = strstr(sentence, "$GPRMC,");

  if (!rmc)
    return -1;

  char status;
  char lat[16], lon[16];
  char ns, ew;

  if (sscanf(rmc, "$GPRMC,%*[^,],%c,%15[^,],%c,%15[^,],%c", &status, lat, &ns, lon, &ew) != 5)
    return -1;

  if (status != 'A')
    return -1;

  if ((ns != 'N' && ns != 'S') || (ew != 'E' && ew != 'W'))
    return -1;

  data->latitude = nmea_to_decimal(lat, ns);
  data->longitude = nmea_to_decimal(lon, ew);

  return 0;
}
