#include "snake.h"

#include <stddef.h>

Direction direction_opposite(Direction direction)
{
    switch (direction)
    {
    case DIR_UP:
        return DIR_DOWN;
    case DIR_DOWN:
        return DIR_UP;
    case DIR_LEFT:
        return DIR_RIGHT;
    case DIR_RIGHT:
        return DIR_LEFT;
    }
    return direction;
}

GridPoint direction_offset(Direction direction)
{
    switch (direction)
    {
    case DIR_UP:
        return (GridPoint){0, -1};
    case DIR_DOWN:
        return (GridPoint){0, 1};
    case DIR_LEFT:
        return (GridPoint){-1, 0};
    case DIR_RIGHT:
        return (GridPoint){1, 0};
    }
    return (GridPoint){0, 0};
}

void snake_init(Snake *snake, GridPoint head, int length, Direction direction)
{
    if (snake == NULL)
    {
        return;
    }
    if (length < 1)
    {
        length = 1;
    }
    if (length > SNAKE_MAX_LENGTH)
    {
        length = SNAKE_MAX_LENGTH;
    }

    const GridPoint back = direction_offset(direction_opposite(direction));
    for (int i = 0; i < length; i++)
    {
        snake->body[i].x = head.x + back.x * i;
        snake->body[i].y = head.y + back.y * i;
    }
    snake->length = length;
    snake->direction = direction;
    snake->next_direction = direction;

    snake->last_tail.x = head.x + back.x * length;
    snake->last_tail.y = head.y + back.y * length;
}

void snake_set_direction(Snake *snake, Direction requested)
{
    if (snake == NULL)
    {
        return;
    }
    if (requested != direction_opposite(snake->direction))
    {
        snake->next_direction = requested;
    }
}

GridPoint snake_next_head(const Snake *snake)
{
    const GridPoint step = direction_offset(snake->next_direction);
    return (GridPoint){snake->body[0].x + step.x, snake->body[0].y + step.y};
}

void snake_move(Snake *snake)
{
    if (snake == NULL || snake->length < 1)
    {
        return;
    }
    const GridPoint new_head = snake_next_head(snake);

    snake->last_tail = snake->body[snake->length - 1];

    for (int i = snake->length - 1; i > 0; i--)
    {
        snake->body[i] = snake->body[i - 1];
    }
    snake->body[0] = new_head;
    snake->direction = snake->next_direction;
}

void snake_grow(Snake *snake)
{
    if (snake == NULL || snake->length >= SNAKE_MAX_LENGTH)
    {
        return;
    }
    snake->body[snake->length] = snake->last_tail;
    snake->length++;
}

bool snake_next_hits_wall(const Snake *snake, int width, int height)
{
    const GridPoint next = snake_next_head(snake);
    return next.x < 0 || next.x >= width || next.y < 0 || next.y >= height;
}

bool snake_check_self_collision(const Snake *snake)
{
    for (int i = 1; i < snake->length; i++)
    {
        if (grid_point_equals(snake->body[0], snake->body[i]))
        {
            return true;
        }
    }
    return false;
}

bool snake_check_food_collision(const Snake *snake, GridPoint food)
{
    return grid_point_equals(snake->body[0], food);
}

bool snake_occupies(const Snake *snake, GridPoint cell)
{
    for (int i = 0; i < snake->length; i++)
    {
        if (grid_point_equals(snake->body[i], cell))
        {
            return true;
        }
    }
    return false;
}
