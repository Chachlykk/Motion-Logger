#include "iio_parser.h"
#include "sensor_config.h"

#include <string.h>
#include <stdint.h>
#include <stddef.h>

static uint64_t read_raw(const uint8_t *buffer, size_t size, uint8_t is_be)
{
  uint64_t value = 0;

  if (is_be) {
    for (size_t i = 0; i < size; i++)
      value = (value << 8) | buffer[i];
  } else {
    for (size_t i = 0; i < size; i++)
      value |= (uint64_t)buffer[i] << (8 * i);
  }
  return value;
}

static int64_t decode_value(uint64_t raw, const iio_channel_t *channel)
{
  if (channel->real_bits >= 64)
    return (int64_t)raw;

  uint64_t mask = (UINT64_C(1) << channel->real_bits) - 1;
  raw &= mask;

  if (channel->is_signed && (raw & (UINT64_C(1) << (channel->real_bits - 1)))) {
    raw |= ~mask;
  }

  return (int64_t)raw;
}

void iio_parse_data(const uint8_t *buffer, const sensor_config_t *sensor, void *device_data)
{
  /* writes to the struct device_data items in direct order
   * uses item size from sensor->channels[i] (the same size must be in struct device_data)
   * sensor.channels order and device_data struct order must be the same
   */

  size_t channel_count = sensor->channel_count;
  int current_shift = 0;

  for (size_t i = 0; i < channel_count; i++) {
    size_t size = (sensor->channels[i].storage_bits) / 8;
    current_shift = (current_shift + size - 1) & ~(size - 1);
    uint64_t raw = read_raw(buffer + current_shift, size, sensor->channels[i].is_be);
    int64_t real_data = decode_value(raw, &sensor->channels[i]);

    memcpy((uint8_t *)device_data + current_shift,
           &real_data, // only for little endian architecture
           size);
    current_shift += size;
  }
}
