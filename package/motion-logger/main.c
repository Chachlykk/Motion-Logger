#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <unistd.h>
#include "sensor_config.h"
#include "logger.h"
#include "stop.h"
#include "app.h"
#include "supervisor.h"

#define LOG_FILE_PATH "/var/log/motion-logger"
#define SHUTDOWN_TIMEOUT_SEC 10

atomic_bool g_stop = false;

int main(void)
{
  sigset_t set;
  sigemptyset(&set);
  sigaddset(&set, SIGTERM);
  sigaddset(&set, SIGINT);
  pthread_sigmask(SIG_BLOCK, &set, NULL);

  FILE *csv = create_log_file(LOG_FILE_PATH, "csv");
  if (csv == NULL) {
    perror("Failed to create csv file");
    return EXIT_FAILURE;
  }
  write_csv_header(csv);

  app_t app = {0};
  app_init(&app, csv);

  int rc = app_start_threads(&app);
  int stuck = 0;
  if (rc == 0)
    stuck = supervise(&set);

  alarm(SHUTDOWN_TIMEOUT_SEC);
  app_shutdown(&app, csv);
  alarm(0);

  return rc == 0 && stuck == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
