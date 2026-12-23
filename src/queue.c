#include "queue.h"

#include <stddef.h>

void queue_init(PointQueue *queue)
{
    if (queue == NULL) {
        return;
    }
    queue->head  = 0;
    queue->count = 0;
}

bool queue_is_empty(const PointQueue *queue)
{
    return queue == NULL || queue->count == 0;
}

bool queue_is_full(const PointQueue *queue)
{
    return queue != NULL && queue->count >= QUEUE_CAPACITY;
}

int queue_size(const PointQueue *queue)
{
    return queue == NULL ? 0 : queue->count;
}

bool queue_enqueue(PointQueue *queue, GridPoint point)
{
    if (queue == NULL || queue_is_full(queue)) {
        return false;
    }
    const int tail = (queue->head + queue->count) % QUEUE_CAPACITY;
    queue->items[tail] = point;
    queue->count++;
    return true;
}

bool queue_dequeue(PointQueue *queue, GridPoint *out)
{
    if (queue == NULL || out == NULL || queue_is_empty(queue)) {
        return false;
    }
    *out = queue->items[queue->head];
    queue->head = (queue->head + 1) % QUEUE_CAPACITY;
    queue->count--;
    return true;
}
