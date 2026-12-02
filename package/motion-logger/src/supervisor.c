#include "supervisor.h"
#include <stdio.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>
#include <stdatomic.h>
#include "heartbeat.h"

atomic_uint g_heartbeat[HB_COUNT];

uint8_t supervise(const sigset_t *set)
{
  struct timespec tmo = {.tv_sec = WD_CHECK_SEC, .tv_nsec = 0};
  unsigned prev[HB_COUNT] = {0};
  unsigned miss[HB_COUNT] = {0};
  int armed[HB_COUNT] = {0};

  while (1) {
    int sig = sigtimedwait(set, NULL, &tmo);

    if (sig == SIGTERM || sig == SIGINT)
      return 0;
    if (sig < 0 && errno == EINTR)
      continue;
    if (sig < 0 && errno != EAGAIN) {
      perror("sigtimedwait");
      return -1;
    }

    // timeout: check thread pulse
    for (int i = 0; i < HB_COUNT; i++) {
      unsigned cur = atomic_load(&g_heartbeat[i]);

      if (!armed[i]) {
        if (cur != 0)
          armed[i] = 1;
        prev[i] = cur;
        continue;
      }

      miss[i] = (cur == prev[i]) ? miss[i] + 1 : 0;
      prev[i] = cur;

      if (miss[i] >= WD_MAX_MISSES) {
        fprintf(stderr, "watchdog: thread %d stacked, finishing app\n", i);
        return -1;
      }
    }
  }
}
