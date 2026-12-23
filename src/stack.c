#include "stack.h"

#include <stddef.h>

void stack_init(PointStack *stack)
{
    if (stack == NULL)
    {
        return;
    }
    stack->top = -1;
}

bool stack_is_empty(const PointStack *stack)
{
    return stack == NULL || stack->top < 0;
}

bool stack_is_full(const PointStack *stack)
{
    return stack != NULL && stack->top >= STACK_CAPACITY - 1;
}

int stack_size(const PointStack *stack)
{
    return stack == NULL ? 0 : stack->top + 1;
}

bool stack_push(PointStack *stack, GridPoint point)
{
    if (stack == NULL || stack_is_full(stack))
    {
        return false;
    }
    stack->top++;
    stack->items[stack->top] = point;
    return true;
}

bool stack_pop(PointStack *stack, GridPoint *out)
{
    if (stack == NULL || out == NULL || stack_is_empty(stack))
    {
        return false;
    }
    *out = stack->items[stack->top];
    stack->top--;
    return true;
}

bool stack_peek(const PointStack *stack, GridPoint *out)
{
    if (stack == NULL || out == NULL || stack_is_empty(stack))
    {
        return false;
    }
    *out = stack->items[stack->top];
    return true;
}
