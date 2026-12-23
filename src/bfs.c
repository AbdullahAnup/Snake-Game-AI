#include "bfs.h"

#include <stddef.h>
#include <string.h>
#include "queue.h"

static bool bfs_can_enter(const Grid *grid, GridPoint cell, GridPoint goal)
{
    return grid_is_walkable(grid, cell) || grid_point_equals(cell, goal);
}

static void bfs_reconstruct_path(GridPoint (*parent)[GRID_MAX_WIDTH],
                                 GridPoint start, GridPoint goal, PathResult *result)
{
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

bool bfs_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result)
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
    memset(visited, 0, sizeof visited);
    memset(parent, 0, sizeof parent);

    PointQueue queue;
    queue_init(&queue);

    visited[start.y][start.x] = true;
    result->visited_nodes = 1;
    bool found = grid_point_equals(start, goal);
    bool queue_overflow = !queue_enqueue(&queue, start);

    while (!found && !queue_overflow && !queue_is_empty(&queue))
    {
        GridPoint current;
        (void)queue_dequeue(&queue, &current);

        GridPoint neighbors[GRID_NEIGHBOR_COUNT];
        const int n = grid_get_neighbors(grid, current, neighbors);
        for (int i = 0; i < n && !found; i++)
        {
            const GridPoint next = neighbors[i];
            if (visited[next.y][next.x] || !bfs_can_enter(grid, next, goal))
            {
                continue;
            }
            visited[next.y][next.x] = true;
            parent[next.y][next.x] = current;
            result->visited_nodes++;

            if (grid_point_equals(next, goal))
            {
                found = true;
            }
            else if (!queue_enqueue(&queue, next))
            {
                queue_overflow = true;
                break;
            }
        }
    }

    if (found)
    {
        bfs_reconstruct_path(parent, start, goal, result);
        result->path_found = true;
    }
    result->execution_time_ms = pathfinding_now_ms() - t_begin;
    return result->path_found;
}
