#ifndef SUPERVISOR_H
#define SUPERVISOR_H

#include <signal.h>
#include <stdint.h>

#define WD_CHECK_SEC 2
#define WD_MAX_MISSES 3

/* check SIGTERM/SIGINT,
 * check thread stucking */
uint8_t supervise(const sigset_t *set);

#endif
