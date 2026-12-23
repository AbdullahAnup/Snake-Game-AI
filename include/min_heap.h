#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <stdbool.h>
#include "common.h"

#define HEAP_CAPACITY (4 * GRID_MAX_CELLS + 1)

typedef struct HeapNode
{
    GridPoint cell;
    int g;
    int f; // g + h: the priority
    unsigned int order;
} HeapNode;

typedef struct MinHeap
{
    HeapNode items[HEAP_CAPACITY];
    int size;
    unsigned int next_order;
} MinHeap;

void heap_init(MinHeap *heap);
bool heap_is_empty(const MinHeap *heap);
bool heap_is_full(const MinHeap *heap);
int heap_size(const MinHeap *heap);

bool heap_push(MinHeap *heap, GridPoint cell, int g, int f);

bool heap_pop(MinHeap *heap, HeapNode *out);

bool heap_peek(const MinHeap *heap, HeapNode *out);

#endif
