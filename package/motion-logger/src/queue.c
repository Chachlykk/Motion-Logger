#include "queue.h"

#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>

void q_init(queue_t *q)
{
  *q = (queue_t){0};
  pthread_mutex_init(&q->lock, NULL);
  pthread_cond_init(&q->not_empty, NULL);
}

void q_push(queue_t *q, queue_item_t s)
{
  pthread_mutex_lock(&q->lock);
  if (q->count == Q_SIZE) {
    free(q->items[q->tail].device_data);
    q->tail = (q->tail + 1) % Q_SIZE;
    q->count--;
  }

  q->items[q->head] = s;
  q->head = (q->head + 1) % Q_SIZE;
  q->count++;
  pthread_cond_signal(&q->not_empty);

  pthread_mutex_unlock(&q->lock);
}

int8_t q_pop_timed(queue_t *q, queue_item_t *s, int timeout_ms)
{
  struct timespec ts;

  if (timeout_ms >= 0) {
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += timeout_ms / 1000;
    ts.tv_nsec += (timeout_ms % 1000) * 1000000L;
    if (ts.tv_nsec >= 1000000000L) {
      ts.tv_sec++;
      ts.tv_nsec -= 1000000000L;
    }
  }

  pthread_mutex_lock(&q->lock);

  while (q->count == 0 && !q->closed) {
    if (timeout_ms < 0) {
      pthread_cond_wait(&q->not_empty, &q->lock);
    } else if (pthread_cond_timedwait(&q->not_empty, &q->lock, &ts) == ETIMEDOUT) {
      pthread_mutex_unlock(&q->lock);
      return -1;
    }
  }

  if (q->count == 0) {
    pthread_mutex_unlock(&q->lock);
    return 0;
  }

  *s = q->items[q->tail];
  q->tail = (q->tail + 1) % Q_SIZE;
  q->count--;

  pthread_mutex_unlock(&q->lock);
  return 1;
}

void q_close(queue_t *q)
{
  pthread_mutex_lock(&q->lock);
  q->closed = 1;
  pthread_cond_broadcast(&q->not_empty);
  pthread_mutex_unlock(&q->lock);
}

void q_destroy(queue_t *q)
{
  while (q->count > 0) {
    free(q->items[q->tail].device_data);
    q->tail = (q->tail + 1) % Q_SIZE;
    q->count--;
  }
  pthread_cond_destroy(&q->not_empty);
  pthread_mutex_destroy(&q->lock);
}
