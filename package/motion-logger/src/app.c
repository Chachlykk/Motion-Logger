#include "app.h"
#include <stdatomic.h>
#include "init_buffer.h"
#include "sensor_config.h"
#include "acquisition.h"
#include "stop.h"

void app_init(app_t *app, FILE *csv)
{
  init_sensors();
  q_init(&app->queue_acquisition);
  q_init(&app->queue_filter);
  app->logger_arg = (logger_arg_t){csv, &app->queue_filter};
  app->filter_arg = (filter_arg_t){&app->queue_acquisition, &app->queue_filter};
}

int8_t app_start_threads(app_t *app)
{
  threads_fn fns[THREAD_COUNT] = {main_acquisition_thread, gps_acquisition_thread, logger_thread,
                                  filter_thread};
  void *args[THREAD_COUNT] = {&app->queue_acquisition, &app->queue_acquisition, &app->logger_arg,
                              &app->filter_arg};

  for (int i = 0; i < THREAD_COUNT; i++) {
    if (pthread_create(&app->threads[i], NULL, fns[i], args[i]) != 0) {
      fprintf(stderr, "Error creating thread %d\n", i);
      return -1;
    }
    app->started[i] = 1;
  }
  return 0;
}

void app_shutdown(app_t *app, FILE *csv)
{
  atomic_store(&g_stop, true);

  for (int i = 0; i < PRODUCERS_COUNT; i++)
    if (app->started[i])
      pthread_join(app->threads[i], NULL);

  q_close(&app->queue_acquisition);
  if (app->started[FILTER])
    pthread_join(app->threads[FILTER], NULL);
  q_close(&app->queue_filter);
  if (app->started[LOGGER])
    pthread_join(app->threads[LOGGER], NULL);
  q_destroy(&app->queue_acquisition);
  q_destroy(&app->queue_filter);

  fclose(csv);
  for (size_t i = 0; i < SENSOR_COUNT; i++) {
    if (iio_buffer_disable(sensors[i].name))
      fprintf(stderr, "Sensor %zu buffer disable failed\n", i);
  }
}
