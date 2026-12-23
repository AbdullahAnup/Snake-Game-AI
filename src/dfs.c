#include "dfs.h"

#include <stddef.h>
#include <string.h>
#include "stack.h"

static bool dfs_can_enter(const Grid *grid, GridPoint cell, GridPoint goal)
{
    return grid_is_walkable(grid, cell) || grid_point_equals(cell, goal);
}

bool dfs_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result)
{
    if (result == NULL)
    {
        return false;
    }
    path_result_init(result);
    if (grid == NULL || !grid_in_bounds(grid, start) || !grid_in_bounds(grid, goal))
    {
        return false;
    }

    const double t_begin = pathfinding_now_ms();

    bool visited[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    GridPoint parent[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    unsigned char next_index[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    memset(visited, 0, sizeof visited);
    memset(parent, 0, sizeof parent);
    memset(next_index, 0, sizeof next_index);

    PointStack stack;
    stack_init(&stack);

    visited[start.y][start.x] = true;
    result->visited_nodes = 1;
    bool found = grid_point_equals(start, goal);
    bool stack_overflow = !stack_push(&stack, start);

    while (!found && !stack_overflow && !stack_is_empty(&stack))
    {
        GridPoint current;
        (void)stack_peek(&stack, &current);

        GridPoint neighbors[GRID_NEIGHBOR_COUNT];
        const int n = grid_get_neighbors(grid, current, neighbors);

        bool descended = false;
        while (!descended && next_index[current.y][current.x] < n)
        {
            const GridPoint next = neighbors[next_index[current.y][current.x]++];
            if (visited[next.y][next.x] || !dfs_can_enter(grid, next, goal))
            {
                continue;
            }
            visited[next.y][next.x] = true;
            parent[next.y][next.x] = current;
            result->visited_nodes++;
            descended = true;

            if (grid_point_equals(next, goal))
            {
                found = true;
            }
            else if (!stack_push(&stack, next))
            {
                stack_overflow = true;
            }
        }

        if (!descended)
        {
            (void)stack_pop(&stack, &current);
        }
    }

    if (found)
    {
        path_reconstruct(parent, start, goal, result);
        result->path_found = true;
    }
    result->execution_time_ms = pathfinding_now_ms() - t_begin;
    return result->path_found;
}
