#ifndef PATHFINDING_H
#define PATHFINDING_H

#include <stdbool.h>
#include "common.h"

typedef enum CellType
{
    CELL_EMPTY = 0,
    CELL_OBSTACLE /* snake body, walls, ... */
} CellType;

typedef struct Grid
{
    int width;
    int height;
    CellType cells[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
} Grid;

typedef struct PathResult
{
    bool path_found;
    GridPoint path[GRID_MAX_CELLS];
    int path_length;
    int visited_nodes;
    double execution_time_ms;
} PathResult;

typedef bool (*PathfindingFunc)(const Grid *grid,
                                GridPoint start,
                                GridPoint goal,
                                PathResult *result);

/* Shared helpers. */
void grid_init(Grid *grid, int width, int height);
bool grid_in_bounds(const Grid *grid, GridPoint point);
bool grid_is_walkable(const Grid *grid, GridPoint point);
void path_result_init(PathResult *result);

#define GRID_NEIGHBOR_COUNT 4

int grid_get_neighbors(const Grid *grid, GridPoint point,
                       GridPoint out[GRID_NEIGHBOR_COUNT]);

int grid_count_reachable(const Grid *grid, GridPoint from);

int grid_count_walkable(const Grid *grid);

void path_reconstruct(GridPoint (*parent)[GRID_MAX_WIDTH],
                      GridPoint start, GridPoint goal, PathResult *result);

double pathfinding_now_ms(void);

#endif /* PATHFINDING_H */
