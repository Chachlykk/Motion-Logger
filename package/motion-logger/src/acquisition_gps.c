#include "acquisition.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <time.h>
#include <stdatomic.h>

#include "gps.h"
#include "queue.h"
#include "stop.h"
#include "heartbeat.h"

static inline int64_t now_mono_ns(void)
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static int gps_open(const char *path)
{
  int fd = open(path, O_RDWR | O_NOCTTY);
  if (fd == -1) {
    perror("open gps");
    return -1;
  }

  struct termios tio;
  if (tcgetattr(fd, &tio) == -1) {
    perror("tcgetattr");
    close(fd);
    return -1;
  }

  cfmakeraw(&tio);
  cfsetispeed(&tio, GPS_BAUD);
  cfsetospeed(&tio, GPS_BAUD);
  tio.c_cflag |= (CLOCAL | CREAD);
  tio.c_cc[VMIN] = 0;
  tio.c_cc[VTIME] = 10;

  if (tcsetattr(fd, TCSANOW, &tio) == -1) {
    perror("tcsetattr");
    close(fd);
    return -1;
  }
  tcflush(fd, TCIFLUSH);
  return fd;
}

static int8_t push_sentence(char *line, size_t len, int64_t ts, queue_t *q)
{
  line[len] = '\0';
  if (len > 0 && line[len - 1] == '\r')
    line[len - 1] = '\0';

  gps_data_t *data = calloc(1, sizeof(*data));
  if (data == NULL)
    return -1;

  if (get_geo(line, data) != 0) {
    free(data);
    return 0;
  }

  data->in_timestamp = ts;
  queue_item_t item = {data, NEO6M};
  q_push(q, item);
  return 0;
}

void *gps_acquisition_thread(void *arg)
{
  queue_t *q = arg;

  int fd = gps_open(GPS_DEV);
  if (fd == -1)
    return NULL;

  char buffer[BUFFER_SIZE];
  size_t pos = 0;
  char ch;
  int64_t sentence_ts = 0;

  // read rx data
  while (!atomic_load(&g_stop)) {
    hb_beat(HB_GPS);
    ssize_t n = read(fd, &ch, 1);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      perror("read gps");
      break;
    }
    if (n == 0)
      continue;

    if (ch == '$') {
      sentence_ts = now_mono_ns();
      pos = 0;
    }

    if (ch == '\n') {
      if (push_sentence(buffer, pos, sentence_ts, q) < 0)
        break;
      pos = 0;
    } else if (pos < BUFFER_SIZE - 1) {
      buffer[pos++] = ch;
    } else {
      pos = 0;
    }
  }

  close(fd);
  return NULL;
}
