#include "init_buffer.h"
#include <string.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>

static int8_t write_attr(const char *path, const char *value);
static int8_t write_device_attr(const char *device, const char *attr, const char *value);
static int8_t write_channel_attr(const char *device, const iio_channel_t *channel);
static int8_t get_name(const char *device, char *out, size_t out_size);

int8_t iio_buffer_disable(const char *device)
{
  char name[PATH_MAX];

  if (get_name(device, name, sizeof(name)) < 0)
    return -1;

  if (write_device_attr(name, "buffer/enable", "0") < 0)
    return -1;

  return 0;
}

int8_t iio_buffer_init(const char *device, const iio_channel_t *channels, size_t channel_count,
                       const char *frequency, int buffer_length)
{
  char name[PATH_MAX];

  if (get_name(device, name, sizeof(name)) < 0)
    return -1;

  if (write_device_attr(name, "buffer/enable", "0") < 0)
    return -1;
  for (size_t i = 0; i < channel_count; i++) {
    if (write_channel_attr(name, &channels[i]) < 0)
      return -1;
  }

  if (write_device_attr(name, "current_timestamp_clock", IIO_TS_CLOCK) < 0)
    fprintf(stderr, "%s: can't set timestamp clock\n", name);

  if (frequency != NULL && write_device_attr(name, "sampling_frequency", frequency) < 0) {
    return -1;
  }

  char length[16];
  snprintf(length, sizeof(length), "%d", buffer_length);

  if (write_device_attr(name, "buffer/length", length) < 0)
    return -1;

  if (write_device_attr(name, "buffer/watermark", "1") < 0)
    return -1;

  if (write_device_attr(name, "buffer/enable", "1") < 0)
    return -1;

  return 0;
}

static int8_t write_attr(const char *path, const char *value)
{
  int fd = open(path, O_WRONLY);
  if (fd < 0) {
    perror(path);
    return -1;
  }

  size_t len = strlen(value);
  ssize_t n = write(fd, value, len);

  if (n < 0) {
    fprintf(stderr, "Failed writing '%s' to '%s': ", value, path);
    perror(NULL);
    close(fd);
    return -1;
  }

  close(fd);

  if (n != (ssize_t)len) {
    errno = EIO;
    perror(path);
    return -1;
  }

  return 0;
}

static int8_t write_device_attr(const char *device, const char *attr, const char *value)
{
  char path[PATH_MAX];

  int n = snprintf(path, sizeof(path), "/sys/bus/iio/devices/%s/%s", device, attr);

  if (n < 0 || (size_t)n >= sizeof(path))
    return -1;

  return write_attr(path, value);
}

static int8_t write_channel_attr(const char *device, const iio_channel_t *channel)
{
  char path[PATH_MAX];

  snprintf(path, sizeof(path), "/sys/bus/iio/devices/%s/scan_elements/%s_en", device,
           channel->name);

  return write_attr(path, "1");
}

static int8_t get_name(const char *device, char *out, size_t out_size)
{
  char real_path[PATH_MAX];

  if (realpath(device, real_path) == NULL) {
    perror("realpath");
    return -1;
  }

  const char *slash = strrchr(real_path, '/');
  const char *base = slash ? slash + 1 : real_path;

  if (snprintf(out, out_size, "%s", base) >= (int)out_size)
    return -1;

  return 0;
}
