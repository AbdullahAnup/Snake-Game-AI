#include "min_heap.h"

#include <stddef.h>

static bool precedes(const HeapNode *a, const HeapNode *b)
{
    if (a->f != b->f)
    {
        return a->f < b->f;
    }
    const int ha = a->f - a->g;
    const int hb = b->f - b->g;
    if (ha != hb)
    {
        return ha < hb;
    }
    return a->order < b->order;
}

static void swap_nodes(HeapNode *a, HeapNode *b)
{
    const HeapNode tmp = *a;
    *a = *b;
    *b = tmp;
}

static void sift_up(MinHeap *heap, int index)
{
    while (index > 0)
    {
        const int parent = (index - 1) / 2;
        if (!precedes(&heap->items[index], &heap->items[parent]))
        {
            break;
        }
        swap_nodes(&heap->items[index], &heap->items[parent]);
        index = parent;
    }
}

static void sift_down(MinHeap *heap, int index)
{
    for (;;)
    {
        const int left = 2 * index + 1;
        const int right = left + 1;
        int best = index;
        if (left < heap->size && precedes(&heap->items[left], &heap->items[best]))
        {
            best = left;
        }
        if (right < heap->size && precedes(&heap->items[right], &heap->items[best]))
        {
            best = right;
        }
        if (best == index)
        {
            break;
        }
        swap_nodes(&heap->items[index], &heap->items[best]);
        index = best;
    }
}

void heap_init(MinHeap *heap)
{
    if (heap == NULL)
    {
        return;
    }
    heap->size = 0;
    heap->next_order = 0;
}

bool heap_is_empty(const MinHeap *heap)
{
    return heap == NULL || heap->size == 0;
}

bool heap_is_full(const MinHeap *heap)
{
    return heap != NULL && heap->size >= HEAP_CAPACITY;
}

int heap_size(const MinHeap *heap)
{
    return heap == NULL ? 0 : heap->size;
}

bool heap_push(MinHeap *heap, GridPoint cell, int g, int f)
{
    if (heap == NULL || heap_is_full(heap))
    {
        return false;
    }
    const int index = heap->size++;
    heap->items[index].cell = cell;
    heap->items[index].g = g;
    heap->items[index].f = f;
    heap->items[index].order = heap->next_order++;
    sift_up(heap, index);
    return true;
}

bool heap_pop(MinHeap *heap, HeapNode *out)
{
    if (heap == NULL || out == NULL || heap_is_empty(heap))
    {
        return false;
    }
    *out = heap->items[0];
    heap->size--;
    if (heap->size > 0)
    {
        heap->items[0] = heap->items[heap->size]; // last node becomes the root
        sift_down(heap, 0);
    }
    return true;
}

bool heap_peek(const MinHeap *heap, HeapNode *out)
{
    if (heap == NULL || out == NULL || heap_is_empty(heap))
    {
        return false;
    }
    *out = heap->items[0];
    return true;
}
