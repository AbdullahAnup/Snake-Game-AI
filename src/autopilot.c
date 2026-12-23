#include "autopilot.h"

#include <stddef.h>
#include <string.h>
#include "bfs.h"
#include "dfs.h"
#include "astar.h"

#if AUTOPILOT_ALGORITHM == AUTOPILOT_BFS
#define AUTOPILOT_SEARCH bfs_find_path
#define AUTOPILOT_NAME "BFS"
#elif AUTOPILOT_ALGORITHM == AUTOPILOT_DFS
#define AUTOPILOT_SEARCH dfs_find_path
#define AUTOPILOT_NAME "DFS"
#elif AUTOPILOT_ALGORITHM == AUTOPILOT_ASTAR
#define AUTOPILOT_SEARCH astar_find_path
#define AUTOPILOT_NAME "A*"
#else
#error "AUTOPILOT_ALGORITHM must be AUTOPILOT_BFS, AUTOPILOT_DFS or AUTOPILOT_ASTAR"
#endif

const char *autopilot_algorithm_name(void)
{
    return AUTOPILOT_NAME;
}

void autopilot_plan_init(AutopilotPlan *plan)
{
    if (plan == NULL)
    {
        return;
    }
    memset(plan, 0, sizeof(*plan));
    plan->direction = DIR_RIGHT;
}

static Direction direction_between(GridPoint from, GridPoint to)
{
    if (to.x > from.x)
    {
        return DIR_RIGHT;
    }
    if (to.x < from.x)
    {
        return DIR_LEFT;
    }
    if (to.y > from.y)
    {
        return DIR_DOWN;
    }
    return DIR_UP;
}

static void build_snapshot(const Grid *board, const Snake *snake, Grid *out)
{
    *out = *board;
    for (int i = 0; i < snake->length; i++)
    {
        const bool is_tail = (i == snake->length - 1) && (i >= 2);
        if (!is_tail)
        {
            out->cells[snake->body[i].y][snake->body[i].x] = CELL_OBSTACLE;
        }
    }
}

static bool path_is_safe(const Grid *board, const Snake *snake, const PathResult *path)
{
    Snake sim = *snake;
    for (int i = 1; i <= path->path_length; i++)
    {
        sim.next_direction = direction_between(path->path[i - 1], path->path[i]);
        snake_move(&sim);
    }
    snake_grow(&sim);

    if (sim.length >= grid_count_walkable(board))
    {
        return true;
    }

    Grid snapshot;
    build_snapshot(board, &sim, &snapshot);
    PathResult to_tail;
    return AUTOPILOT_SEARCH(&snapshot, sim.body[0], sim.body[sim.length - 1], &to_tail);
}

static void choose(AutopilotPlan *plan, GridPoint from, GridPoint to, bool toward_food)
{
    plan->has_move = true;
    plan->direction = direction_between(from, to);
    plan->toward_food = toward_food;
}

bool autopilot_plan_move(const Grid *board, const Snake *snake, GridPoint food,
                         AutopilotPlan *plan)
{
    if (plan == NULL)
    {
        return false;
    }
    autopilot_plan_init(plan);
    if (board == NULL || snake == NULL || snake->length < 1)
    {
        return false;
    }

    Grid snapshot;
    build_snapshot(board, snake, &snapshot);
    const GridPoint head = snake->body[0];

    if (AUTOPILOT_SEARCH(&snapshot, head, food, &plan->path) &&
        plan->path.path_length >= 1 &&
        path_is_safe(board, snake, &plan->path))
    {
        choose(plan, head, plan->path.path[1], true);
        return true;
    }

    {
        GridPoint around[GRID_NEIGHBOR_COUNT];
        const int count = grid_get_neighbors(&snapshot, head, around);
        int best_distance = -1;
        int best_to_food = 0;
        int best = -1;
        for (int i = 0; i < count; i++)
        {
            if (!grid_is_walkable(&snapshot, around[i]))
            {
                continue;
            }
            Snake after = *snake;
            after.next_direction = direction_between(head, around[i]);
            snake_move(&after);
            if (grid_point_equals(around[i], food))
            {
                snake_grow(&after);
            }

            Grid after_grid;
            build_snapshot(board, &after, &after_grid);
            PathResult to_tail;
            if (!AUTOPILOT_SEARCH(&after_grid, after.body[0],
                                  after.body[after.length - 1], &to_tail))
            {
                continue;
            }
            const int to_food = astar_manhattan_distance(around[i], food);
            if (to_tail.path_length > best_distance ||
                (to_tail.path_length == best_distance && to_food < best_to_food))
            {
                best_distance = to_tail.path_length;
                best_to_food = to_food;
                best = i;
            }
        }
        if (best >= 0)
        {
            choose(plan, head, around[best], false);
            return true;
        }
    }

    GridPoint neighbors[GRID_NEIGHBOR_COUNT];
    const int n = grid_get_neighbors(&snapshot, head, neighbors);
    int best_area = 0;
    int best = -1;
    for (int i = 0; i < n; i++)
    {
        const int area = grid_count_reachable(&snapshot, neighbors[i]);
        if (area > best_area)
        {
            best_area = area;
            best = i;
        }
    }
    if (best >= 0)
    {
        choose(plan, head, neighbors[best], false);
        return true;
    }
    return false;
}
