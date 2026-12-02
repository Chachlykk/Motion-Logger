#include "acquisition.h"

#include <sys/epoll.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>

#include "sensor_config.h"
#include "iio_parser.h"
#include "queue.h"
#include "stop.h"
#include "heartbeat.h"

static void read_device(int fd, queue_t *q);

static int fds[SENSOR_COUNT] = {[0 ... SENSOR_COUNT - 1] = -1};

void *main_acquisition_thread(void *arg)
{
  queue_t *q = arg;

  // create epoll
  int epfd = epoll_create1(0);
  if (epfd < 0) {
    perror("epoll_create1");
    return NULL;
  }
  struct epoll_event event = {0};
  event.events = EPOLLIN;

  for (size_t i = 0; i < SENSOR_COUNT; i++) {
    fds[i] = open(sensors[i].name, O_RDONLY | O_NONBLOCK);
    if (fds[i] < 0) {
      perror("open");
      continue;
    }

    event.data.fd = fds[i];
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, fds[i], &event) < 0) {
      perror("epoll_ctl");
      close(fds[i]);
      fds[i] = -1;
    }
  }

  // wait epoll event
  struct epoll_event events[8];
  while (!atomic_load(&g_stop)) {
    int count = epoll_wait(epfd, events, 8, 1000);
    hb_beat(HB_MAIN_ACQ);
    if (count < 0) {
      perror("epoll_wait");
      continue;
    }
    for (int i = 0; i < count; i++)
      read_device(events[i].data.fd, q);
  }

  // end thread
  for (size_t i = 0; i < SENSOR_COUNT; i++) {
    if (fds[i] >= 0)
      close(fds[i]);
  }
  close(epfd);
  return NULL;
}

static void read_device_data(sensor_name_t sensor_name, uint32_t calloc_size, const uint8_t *buffer,
                             queue_t *q)
{
  void *device_data = calloc(1, calloc_size);
  if (device_data == NULL) {
    perror("calloc");
    return;
  }
  iio_parse_data(buffer, &sensors[sensor_name], device_data);
  queue_item_t item = {device_data, sensor_name};
  q_push(q, item);
}

static void read_device(int fd, queue_t *q)
{
  uint8_t buffer[BUFFER_SIZE];

  ssize_t n = read(fd, buffer, sizeof(buffer));
  if (n <= 0)
    return;

  if (fd == fds[ADXL345])
    read_device_data(ADXL345, sizeof(adxl_data_t), buffer, q);

  else if (fd == fds[MPU6050])
    read_device_data(MPU6050, sizeof(mpu_data_t), buffer, q);

  else if (fd == fds[BMP180])
    read_device_data(BMP180, sizeof(bmp_data_t), buffer, q);

  else if (fd == fds[HMC5843])
    read_device_data(HMC5843, sizeof(hmc_data_t), buffer, q);
}
