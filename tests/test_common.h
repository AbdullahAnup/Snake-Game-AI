#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <stdio.h>
#include <string.h>
#include "pathfinding.h"

#define TEST_INF 1000000

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                  \
    do                                                               \
    {                                                                \
        g_checks++;                                                  \
        if (!(cond))                                                 \
        {                                                            \
            g_failures++;                                            \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                            \
    } while (0)

static inline GridPoint pt(int x, int y) { return (GridPoint){x, y}; }
static inline int abs_int(int v) { return v < 0 ? -v : v; }

static inline void load_map(Grid *g, const char *const *rows, int h, GridPoint *start, GridPoint *goal)
{
    const int w = (int)strlen(rows[0]);
    grid_init(g, w, h);
    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            switch (rows[y][x])
            {
            case '#':
                g->cells[y][x] = CELL_OBSTACLE;
                break;
            case 'S':
                *start = pt(x, y);
                break;
            case 'G':
                *goal = pt(x, y);
                break;
            default:
                break;
            }
        }
    }
}

static inline int oracle_distance(const Grid *g, GridPoint start, GridPoint goal, int *reachable)
{
    static int dist[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    for (int y = 0; y < g->height; y++)
    {
        for (int x = 0; x < g->width; x++)
        {
            dist[y][x] = TEST_INF;
        }
    }
    dist[start.y][start.x] = 0;
    const int dx[4] = {0, 0, -1, 1}, dy[4] = {-1, 1, 0, 0};
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (int y = 0; y < g->height; y++)
        {
            for (int x = 0; x < g->width; x++)
            {
                if (dist[y][x] == TEST_INF)
                {
                    continue;
                }
                for (int d = 0; d < 4; d++)
                {
                    const GridPoint n = pt(x + dx[d], y + dy[d]);
                    if (!grid_in_bounds(g, n))
                    {
                        continue;
                    }
                    const bool enterable = grid_is_walkable(g, n) || grid_point_equals(n, goal);
                    if (enterable && dist[y][x] + 1 < dist[n.y][n.x])
                    {
                        dist[n.y][n.x] = dist[y][x] + 1;
                        changed = true;
                    }
                }
            }
        }
    }
    if (reachable != NULL)
    {
        int count = 0;
        for (int y = 0; y < g->height; y++)
        {
            for (int x = 0; x < g->width; x++)
            {
                if (dist[y][x] != TEST_INF)
                {
                    count++;
                }
            }
        }
        *reachable = count;
    }
    return dist[goal.y][goal.x] == TEST_INF ? -1 : dist[goal.y][goal.x];
}

static inline bool path_is_valid(const Grid *g, GridPoint start, GridPoint goal, const PathResult *r)
{
    if (!r->path_found || r->path_length < 0 || r->path_length >= GRID_MAX_CELLS)
    {
        return false;
    }
    if (!grid_point_equals(r->path[0], start))
    {
        return false;
    }
    if (!grid_point_equals(r->path[r->path_length], goal))
    {
        return false;
    }
    for (int i = 0; i <= r->path_length; i++)
    {
        if (!grid_in_bounds(g, r->path[i]))
        {
            return false;
        }
        if (i > 0)
        {
            const int step = abs_int(r->path[i].x - r->path[i - 1].x) +
                             abs_int(r->path[i].y - r->path[i - 1].y);
            if (step != 1)
            {
                return false;
            }
        }
        if (i > 0 && i < r->path_length && !grid_is_walkable(g, r->path[i]))
        {
            return false;
        }
        for (int j = 0; j < i; j++)
        {
            if (grid_point_equals(r->path[i], r->path[j]))
            {
                return false;
            }
        }
    }
    return true;
}

static unsigned int g_rng = 2463534242u;
static inline int rnd(int n)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return (int)(g_rng % (unsigned int)n);
}

#endif
