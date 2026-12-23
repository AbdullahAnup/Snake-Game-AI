#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>

#define GRID_MAX_WIDTH 40
#define GRID_MAX_HEIGHT 30
#define GRID_MAX_CELLS (GRID_MAX_WIDTH * GRID_MAX_HEIGHT)

#define GRID_WIDTH 30
#define GRID_HEIGHT 20
_Static_assert(GRID_WIDTH <= GRID_MAX_WIDTH, "GRID_WIDTH exceeds GRID_MAX_WIDTH");
_Static_assert(GRID_HEIGHT <= GRID_MAX_HEIGHT, "GRID_HEIGHT exceeds GRID_MAX_HEIGHT");

#define CELL_SIZE 26
#define HUD_HEIGHT 60
#define BOARD_WIDTH_PX (GRID_WIDTH * CELL_SIZE)
#define BOARD_HEIGHT_PX (GRID_HEIGHT * CELL_SIZE)
#define WINDOW_WIDTH BOARD_WIDTH_PX
#define WINDOW_HEIGHT (HUD_HEIGHT + BOARD_HEIGHT_PX)
#define TARGET_FPS 60

typedef struct GridPoint
{
    int x;
    int y;
} GridPoint;

static inline bool grid_point_equals(GridPoint a, GridPoint b)
{
    return a.x == b.x && a.y == b.y;
}

#endif
