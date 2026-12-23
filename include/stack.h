#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include "common.h"

#define STACK_CAPACITY GRID_MAX_CELLS

typedef struct PointStack
{
    GridPoint items[STACK_CAPACITY];
    int top;
} PointStack;

void stack_init(PointStack *stack);
bool stack_is_empty(const PointStack *stack);
bool stack_is_full(const PointStack *stack);
int stack_size(const PointStack *stack);

bool stack_push(PointStack *stack, GridPoint point);
bool stack_pop(PointStack *stack, GridPoint *out);
bool stack_peek(const PointStack *stack, GridPoint *out);

#endif /* STACK_H */
