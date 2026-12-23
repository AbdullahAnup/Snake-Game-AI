#ifndef SNAKE_H
#define SNAKE_H

#include <stdbool.h>
#include "common.h"

#define SNAKE_MAX_LENGTH GRID_MAX_CELLS

typedef enum Direction
{
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

typedef struct Snake
{
    GridPoint body[SNAKE_MAX_LENGTH];
    int length;
    Direction direction;
    Direction next_direction;
    GridPoint last_tail;
} Snake;

Direction direction_opposite(Direction direction);
GridPoint direction_offset(Direction direction);

void snake_init(Snake *snake, GridPoint head, int length, Direction direction);

void snake_set_direction(Snake *snake, Direction requested);

GridPoint snake_next_head(const Snake *snake);

void snake_move(Snake *snake);

void snake_grow(Snake *snake);

bool snake_next_hits_wall(const Snake *snake, int width, int height);

bool snake_check_self_collision(const Snake *snake);

bool snake_check_food_collision(const Snake *snake, GridPoint food);

bool snake_occupies(const Snake *snake, GridPoint cell);

#endif /* SNAKE_H */
