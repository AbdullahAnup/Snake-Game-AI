#ifndef QUEUE_H
#define QUEUE_H

#include <stdbool.h>
#include "common.h"

#define QUEUE_CAPACITY GRID_MAX_CELLS

typedef struct PointQueue
{
    GridPoint items[QUEUE_CAPACITY];
    int head;
    int count;
} PointQueue;

void queue_init(PointQueue *queue);
bool queue_is_empty(const PointQueue *queue);
bool queue_is_full(const PointQueue *queue);
int queue_size(const PointQueue *queue);

bool queue_enqueue(PointQueue *queue, GridPoint point);

bool queue_dequeue(PointQueue *queue, GridPoint *out);

#endif /* QUEUE_H */
