
#include <stdio.h>
#include <string.h>
#include "bfs.h"
#include "queue.h"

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

#define INF 1000000

static GridPoint pt(int x, int y) { return (GridPoint){x, y}; }
static int abs_int(int v) { return v < 0 ? -v : v; }

static void load_map(Grid *g, const char *const *rows, int h, GridPoint *start, GridPoint *goal)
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

static int oracle_distance(const Grid *g, GridPoint start, GridPoint goal, int *reachable)
{
    static int dist[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    for (int y = 0; y < g->height; y++)
    {
        for (int x = 0; x < g->width; x++)
        {
            dist[y][x] = INF;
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
                if (dist[y][x] == INF)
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
                if (dist[y][x] != INF)
                {
                    count++;
                }
            }
        }
        *reachable = count;
    }
    return dist[goal.y][goal.x] == INF ? -1 : dist[goal.y][goal.x];
}

static bool path_is_valid(const Grid *g, GridPoint start, GridPoint goal, const PathResult *r)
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
        { /* no repeated cell */
            if (grid_point_equals(r->path[i], r->path[j]))
            {
                return false;
            }
        }
    }
    return true;
}

static bool run_and_verify(const Grid *g, GridPoint start, GridPoint goal, PathResult *r,
                           int expected_length)
{
    const bool found = bfs_find_path(g, start, goal, r);
    int reachable = 0;
    const int oracle = oracle_distance(g, start, goal, &reachable);
    bool ok = (found == r->path_found) && (found == (oracle >= 0));
    if (found)
    {
        ok = ok && path_is_valid(g, start, goal, r) && r->path_length == oracle;
        ok = ok && r->visited_nodes >= 1 && r->visited_nodes <= reachable;
    }
    else
    {
        ok = ok && r->path_length == 0 && r->visited_nodes == reachable; /* explored everything */
    }
    if (expected_length >= 0)
    {
        ok = ok && (r->path_length == expected_length);
    }
    ok = ok && r->execution_time_ms >= 0.0;
    return ok;
}

static void test_queue(void)
{
    printf("queue\n");
    PointQueue q;
    GridPoint out = pt(-1, -1);
    queue_init(&q);
    CHECK(queue_is_empty(&q) && !queue_is_full(&q) && queue_size(&q) == 0);
    CHECK(!queue_dequeue(&q, &out));
    CHECK(out.x == -1 && out.y == -1);

    CHECK(queue_enqueue(&q, pt(1, 1)));
    CHECK(queue_enqueue(&q, pt(2, 2)));
    CHECK(queue_enqueue(&q, pt(3, 3)));
    CHECK(queue_size(&q) == 3 && !queue_is_empty(&q));
    CHECK(queue_dequeue(&q, &out) && out.x == 1);
    CHECK(queue_dequeue(&q, &out) && out.x == 2);
    CHECK(queue_dequeue(&q, &out) && out.x == 3);
    CHECK(queue_is_empty(&q));

    queue_init(&q);
    for (int i = 0; i < QUEUE_CAPACITY; i++)
    {
        CHECK(queue_enqueue(&q, pt(i, 0)));
    }
    CHECK(queue_is_full(&q) && queue_size(&q) == QUEUE_CAPACITY);
    CHECK(!queue_enqueue(&q, pt(-5, -5)));
    CHECK(queue_size(&q) == QUEUE_CAPACITY);

    for (int i = 0; i < 10; i++)
    {
        CHECK(queue_dequeue(&q, &out) && out.x == i);
    }
    for (int i = 0; i < 10; i++)
    {
        CHECK(queue_enqueue(&q, pt(QUEUE_CAPACITY + i, 0)));
    }
    CHECK(queue_is_full(&q));
    for (int i = 10; i < QUEUE_CAPACITY + 10; i++)
    {
        CHECK(queue_dequeue(&q, &out) && out.x == i);
    }
    CHECK(queue_is_empty(&q));

    int next_in = 0, next_out = 0;
    bool order_ok = true;
    for (int i = 0; i < 5 * QUEUE_CAPACITY; i++)
    {
        queue_enqueue(&q, pt(next_in++, 0));
        queue_enqueue(&q, pt(next_in++, 0));
        if (!queue_dequeue(&q, &out) || out.x != next_out++)
        {
            order_ok = false;
        }
        if (!queue_dequeue(&q, &out) || out.x != next_out++)
        {
            order_ok = false;
        }
    }
    CHECK(order_ok && queue_is_empty(&q));

    /* NULL safety. */
    CHECK(!queue_enqueue(NULL, pt(0, 0)) && !queue_dequeue(NULL, &out) && queue_is_empty(NULL));
}

static void test_direct_path(void)
{
    printf("direct path\n");
    const char *map[] = {"S...G"};
    Grid g;
    GridPoint s = pt(0, 0), t = pt(0, 0);
    PathResult r;
    load_map(&g, map, 1, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, 4));
    CHECK(r.path_found && r.path_length == 4);
    for (int i = 0; i <= 4; i++)
    {
        CHECK(r.path[i].x == i && r.path[i].y == 0);
    }
    CHECK(r.path[1].x == 1);
    CHECK(r.visited_nodes == 5);
}

static void test_multiple_turns(void)
{
    printf("path with multiple turns\n");
    const char *map[] = {"S#...", ".#.#.", ".#.#.", "...#G", "##..."};
    Grid g;
    GridPoint s = pt(0, 0), t = pt(0, 0);
    PathResult r;
    load_map(&g, map, 5, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, 9));
}

static void test_obstacle_avoidance(void)
{
    printf("obstacle avoidance\n");
    const char *map[] = {"S..#.", "...#.", "...#G", "....."};
    Grid g;
    GridPoint s = pt(0, 0), t = pt(0, 0);
    PathResult r;
    load_map(&g, map, 4, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, 8));
    for (int i = 0; i <= r.path_length; i++)
    {
        CHECK(!(r.path[i].x == 3 && r.path[i].y < 3));
    }
}

static void test_blocked_target(void)
{
    printf("completely blocked target\n");
    const char *map[] = {"S....", "....#", "...#G", "....#"};
    Grid g;
    GridPoint s = pt(0, 0), t = pt(0, 0);
    PathResult r;
    load_map(&g, map, 4, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, -1));
    CHECK(!r.path_found && r.path_length == 0);
    CHECK(r.visited_nodes == 4 * 5 - 4);
}

static void test_start_equals_target(void)
{
    printf("start == target\n");
    Grid g;
    PathResult r;
    grid_init(&g, 6, 6);
    CHECK(bfs_find_path(&g, pt(3, 3), pt(3, 3), &r));
    CHECK(r.path_found && r.path_length == 0 && r.visited_nodes == 1);
    CHECK(grid_point_equals(r.path[0], pt(3, 3)));
    CHECK(path_is_valid(&g, pt(3, 3), pt(3, 3), &r));
}

static void test_boundaries(void)
{
    printf("start near the grid boundary\n");
    Grid g;
    PathResult r;
    grid_init(&g, 6, 4);
    const GridPoint corners[4] = {pt(0, 0), pt(5, 0), pt(0, 3), pt(5, 3)};
    for (int a = 0; a < 4; a++)
    {
        for (int b = 0; b < 4; b++)
        {
            const int expected = abs_int(corners[a].x - corners[b].x) + abs_int(corners[a].y - corners[b].y);
            CHECK(run_and_verify(&g, corners[a], corners[b], &r, expected));
        }
    }
    /* Edge (not corner) starts. */
    CHECK(run_and_verify(&g, pt(3, 0), pt(3, 3), &r, 3));
    CHECK(run_and_verify(&g, pt(0, 2), pt(5, 2), &r, 5));
    /* Out-of-bounds endpoints are rejected safely. */
    CHECK(!bfs_find_path(&g, pt(-1, 0), pt(2, 2), &r) && !r.path_found);
    CHECK(!bfs_find_path(&g, pt(2, 2), pt(6, 0), &r) && !r.path_found);
    CHECK(!bfs_find_path(&g, pt(0, 4), pt(2, 2), &r));
    /* Full-size grid corner to corner. */
    grid_init(&g, GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    CHECK(run_and_verify(&g, pt(0, 0), pt(GRID_MAX_WIDTH - 1, GRID_MAX_HEIGHT - 1), &r,
                         GRID_MAX_WIDTH - 1 + GRID_MAX_HEIGHT - 1));
}

static void test_unreachable(void)
{
    printf("unreachable target (wall splits the grid)\n");
    const char *map[] = {"S.#..", "..#..", "..#.G"};
    Grid g;
    GridPoint s = pt(0, 0), t = pt(0, 0);
    PathResult r;
    load_map(&g, map, 3, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, -1));
    CHECK(!r.path_found && r.visited_nodes == 6);
}

static void test_larger_grid(void)
{
    printf("larger grid (serpentine maze, 40x30)\n");
    Grid g;
    PathResult r;
    grid_init(&g, GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    for (int y = 1; y < GRID_MAX_HEIGHT; y += 2)
    {
        const int gap = (((y - 1) / 2) % 2 == 0) ? GRID_MAX_WIDTH - 1 : 0;
        for (int x = 0; x < GRID_MAX_WIDTH; x++)
        {
            if (x != gap)
            {
                g.cells[y][x] = CELL_OBSTACLE;
            }
        }
    }

    CHECK(run_and_verify(&g, pt(0, 0), pt(0, 28), &r, 574));
    printf("  serpentine: length=%d visited=%d time=%.4f ms\n",
           r.path_length, r.visited_nodes, r.execution_time_ms);
}

static void test_snake_specific_rules(void)
{
    printf("start/goal marked as obstacle (snake head / food cell)\n");
    Grid g;
    PathResult r;
    grid_init(&g, 5, 5);
    g.cells[2][2] = CELL_OBSTACLE;
    g.cells[4][4] = CELL_OBSTACLE;
    CHECK(run_and_verify(&g, pt(2, 2), pt(4, 4), &r, 4));
    CHECK(path_is_valid(&g, pt(2, 2), pt(4, 4), &r));

    grid_init(&g, 5, 5);
    g.cells[1][2] = g.cells[3][2] = g.cells[2][1] = g.cells[2][3] = CELL_OBSTACLE;
    CHECK(run_and_verify(&g, pt(2, 2), pt(0, 0), &r, -1));
    CHECK(r.visited_nodes == 1);

    Grid copy = g;
    (void)bfs_find_path(&g, pt(2, 2), pt(0, 0), &r);
    CHECK(memcmp(&copy, &g, sizeof g) == 0);
}

static void test_invalid_arguments(void)
{
    printf("invalid arguments\n");
    Grid g;
    PathResult r;
    grid_init(&g, 4, 4);
    CHECK(!bfs_find_path(&g, pt(0, 0), pt(1, 1), NULL));
    CHECK(!bfs_find_path(NULL, pt(0, 0), pt(1, 1), &r) && !r.path_found);
    PathfindingFunc fn = bfs_find_path;
    CHECK(fn(&g, pt(0, 0), pt(3, 3), &r) && r.path_length == 6);
}

static unsigned int g_rng = 2463534242u;
static int rnd(int n)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return (int)(g_rng % (unsigned int)n);
}

static void test_random_grids(void)
{
    printf("random grids vs oracle (3000 cases)\n");
    int failures_before = g_failures, found_count = 0, unreachable_count = 0;
    for (int i = 0; i < 3000; i++)
    {
        Grid g;
        PathResult r;
        const int w = 1 + rnd(GRID_MAX_WIDTH), h = 1 + rnd(GRID_MAX_HEIGHT);
        grid_init(&g, w, h);
        const int density = rnd(46); /* 0..45 % obstacles */
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                if (rnd(100) < density)
                {
                    g.cells[y][x] = CELL_OBSTACLE;
                }
            }
        }
        const GridPoint s = pt(rnd(w), rnd(h)), t = pt(rnd(w), rnd(h));
        const bool ok = run_and_verify(&g, s, t, &r, -1);
        CHECK(ok);
        if (!ok)
        {
            printf("  case %d: %dx%d start(%d,%d) goal(%d,%d)\n", i, w, h, s.x, s.y, t.x, t.y);
        }
        if (r.path_found)
        {
            found_count++;
        }
        else
        {
            unreachable_count++;
        }
    }
    printf("  found=%d unreachable=%d (%s)\n", found_count, unreachable_count,
           g_failures == failures_before ? "all matched oracle" : "MISMATCHES");
}

int main(void)
{
    test_queue();
    test_direct_path();
    test_multiple_turns();
    test_obstacle_avoidance();
    test_blocked_target();
    test_start_equals_target();
    test_boundaries();
    test_unreachable();
    test_larger_grid();
    test_snake_specific_rules();
    test_invalid_arguments();
    test_random_grids();
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
