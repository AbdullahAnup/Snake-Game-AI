
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 199309L
#endif

#include "pathfinding.h"

#include <stddef.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

void grid_init(Grid *grid, int width, int height)
{
    if (grid == NULL)
    {
        return;
    }
    if (width > GRID_MAX_WIDTH)
    {
        width = GRID_MAX_WIDTH;
    }
    if (height > GRID_MAX_HEIGHT)
    {
        height = GRID_MAX_HEIGHT;
    }
    if (width < 0)
    {
        width = 0;
    }
    if (height < 0)
    {
        height = 0;
    }

    memset(grid, 0, sizeof(*grid));
    grid->width = width;
    grid->height = height;
}

bool grid_in_bounds(const Grid *grid, GridPoint point)
{
    return grid != NULL &&
           point.x >= 0 && point.x < grid->width &&
           point.y >= 0 && point.y < grid->height;
}

bool grid_is_walkable(const Grid *grid, GridPoint point)
{
    return grid_in_bounds(grid, point) &&
           grid->cells[point.y][point.x] == CELL_EMPTY;
}

void path_result_init(PathResult *result)
{
    if (result == NULL)
    {
        return;
    }
    memset(result, 0, sizeof(*result));
}

int grid_get_neighbors(const Grid *grid, GridPoint point,
                       GridPoint out[GRID_NEIGHBOR_COUNT])
{

    static const GridPoint offsets[GRID_NEIGHBOR_COUNT] = {
        {0, -1}, {0, 1}, {-1, 0}, {1, 0}};

    if (grid == NULL || out == NULL)
    {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < GRID_NEIGHBOR_COUNT; i++)
    {
        const GridPoint candidate = {point.x + offsets[i].x, point.y + offsets[i].y};
        if (grid_in_bounds(grid, candidate))
        {
            out[count++] = candidate;
        }
    }
    return count;
}

int grid_count_walkable(const Grid *grid)
{
    if (grid == NULL)
    {
        return 0;
    }
    int count = 0;
    for (int y = 0; y < grid->height; y++)
    {
        for (int x = 0; x < grid->width; x++)
        {
            if (grid->cells[y][x] == CELL_EMPTY)
            {
                count++;
            }
        }
    }
    return count;
}

int grid_count_reachable(const Grid *grid, GridPoint from)
{
    if (grid == NULL || !grid_is_walkable(grid, from))
    {
        return 0;
    }
    bool seen[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    GridPoint stack[GRID_MAX_CELLS];
    memset(seen, 0, sizeof seen);

    int top = 0;
    int count = 0;
    seen[from.y][from.x] = true;
    stack[top++] = from;
    while (top > 0)
    {
        const GridPoint current = stack[--top];
        count++;

        GridPoint neighbors[GRID_NEIGHBOR_COUNT];
        const int n = grid_get_neighbors(grid, current, neighbors);
        for (int i = 0; i < n; i++)
        {
            const GridPoint next = neighbors[i];
            if (!seen[next.y][next.x] && grid_is_walkable(grid, next))
            {
                seen[next.y][next.x] = true;
                stack[top++] = next;
            }
        }
    }
    return count;
}

void path_reconstruct(GridPoint (*parent)[GRID_MAX_WIDTH],
                      GridPoint start, GridPoint goal, PathResult *result)
{
    if (parent == NULL || result == NULL)
    {
        return;
    }

    int steps = 0;
    GridPoint cell = goal;
    while (!grid_point_equals(cell, start) && steps < GRID_MAX_CELLS - 1)
    {
        cell = parent[cell.y][cell.x];
        steps++;
    }

    result->path_length = steps;
    cell = goal;
    for (int i = steps; i >= 0; i--)
    {
        result->path[i] = cell;
        cell = parent[cell.y][cell.x];
    }
}

double pathfinding_now_ms(void)
{
#ifdef _WIN32
    LARGE_INTEGER frequency, counter;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / (double)frequency.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1.0e6;
#endif
}
