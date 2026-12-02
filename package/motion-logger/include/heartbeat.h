#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#include <stdatomic.h>

typedef enum { HB_MAIN_ACQ, HB_GPS, HB_COUNT } hb_index_t;

extern atomic_uint g_heartbeat[HB_COUNT];

static inline void hb_beat(hb_index_t i)
{
  atomic_fetch_add_explicit(&g_heartbeat[i], 1, memory_order_relaxed);
}

#endif
