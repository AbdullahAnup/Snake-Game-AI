#include "astar.h"

#include <limits.h>
#include <stddef.h>
#include "min_heap.h"

#define ASTAR_INFINITY (INT_MAX / 2)

typedef enum NodeState
{
    NODE_UNSEEN = 0,
    NODE_OPEN,
    NODE_CLOSED
} NodeState;

int astar_manhattan_distance(GridPoint a, GridPoint b)
{
    const int dx = a.x > b.x ? a.x - b.x : b.x - a.x;
    const int dy = a.y > b.y ? a.y - b.y : b.y - a.y;
    return dx + dy;
}

static bool astar_can_enter(const Grid *grid, GridPoint cell, GridPoint goal)
{
    return grid_is_walkable(grid, cell) || grid_point_equals(cell, goal);
}

bool astar_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result)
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

    int g_cost[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    GridPoint parent[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    NodeState state[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];

    for (int y = 0; y < grid->height; y++)
    {
        for (int x = 0; x < grid->width; x++)
        {
            g_cost[y][x] = ASTAR_INFINITY;
            parent[y][x] = (GridPoint){0, 0};
            state[y][x] = NODE_UNSEEN;
        }
    }

    MinHeap open;
    heap_init(&open);

    g_cost[start.y][start.x] = 0;
    state[start.y][start.x] = NODE_OPEN;
    result->visited_nodes = 1;
    bool heap_overflow = !heap_push(&open, start, 0, astar_manhattan_distance(start, goal));
    bool found = false;

    while (!found && !heap_overflow && !heap_is_empty(&open))
    {
        HeapNode node;
        (void)heap_pop(&open, &node);
        const GridPoint current = node.cell;

        if (node.g != g_cost[current.y][current.x] ||
            state[current.y][current.x] == NODE_CLOSED)
        {
            continue;
        }

        if (grid_point_equals(current, goal))
        {
            found = true;
            break;
        }
        state[current.y][current.x] = NODE_CLOSED;

        GridPoint neighbors[GRID_NEIGHBOR_COUNT];
        const int n = grid_get_neighbors(grid, current, neighbors);
        for (int i = 0; i < n; i++)
        {
            const GridPoint next = neighbors[i];
            if (!astar_can_enter(grid, next, goal))
            {
                continue;
            }
            const int tentative_g = g_cost[current.y][current.x] + 1;
            if (tentative_g >= g_cost[next.y][next.x])
            {
                continue;
            }

            if (state[next.y][next.x] == NODE_UNSEEN)
            {
                result->visited_nodes++;
            }
            g_cost[next.y][next.x] = tentative_g;
            parent[next.y][next.x] = current;
            state[next.y][next.x] = NODE_OPEN;

            const int f = tentative_g + astar_manhattan_distance(next, goal);
            if (!heap_push(&open, next, tentative_g, f))
            {
                heap_overflow = true;
                break;
            }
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
