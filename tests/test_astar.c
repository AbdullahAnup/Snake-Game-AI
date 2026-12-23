
#include "test_common.h"
#include "astar.h"
#include "min_heap.h"

static bool run_and_verify(const Grid *g, GridPoint start, GridPoint goal, PathResult *r,
                           int expected_length)
{
    const bool found = astar_find_path(g, start, goal, r);
    int reachable = 0;
    const int oracle = oracle_distance(g, start, goal, &reachable);
    bool ok = (found == r->path_found) && (found == (oracle >= 0));
    if (found)
    {
        ok = ok && path_is_valid(g, start, goal, r);
        ok = ok && r->path_length == oracle;
        ok = ok && r->path_length >= astar_manhattan_distance(start, goal);
        ok = ok && r->visited_nodes >= r->path_length + 1;
        ok = ok && r->visited_nodes <= reachable;
    }
    else
    {
        ok = ok && r->path_length == 0 && r->visited_nodes == reachable;
    }
    if (expected_length >= 0)
    {
        ok = ok && (r->path_length == expected_length);
    }
    return ok && r->execution_time_ms >= 0.0;
}

typedef struct RefNode
{
    int f, g;
    unsigned int order;
    bool alive;
} RefNode;

static int ref_best(const RefNode *ref, int n)
{
    int best = -1;
    for (int i = 0; i < n; i++)
    {
        if (!ref[i].alive)
        {
            continue;
        }
        if (best < 0)
        {
            best = i;
            continue;
        }
        const int hi = ref[i].f - ref[i].g, hb = ref[best].f - ref[best].g;
        if (ref[i].f < ref[best].f ||
            (ref[i].f == ref[best].f && (hi < hb || (hi == hb && ref[i].order < ref[best].order))))
        {
            best = i;
        }
    }
    return best;
}

static void test_heap(void)
{
    printf("min-heap\n");
    static MinHeap h;
    HeapNode out;
    heap_init(&h);
    CHECK(heap_is_empty(&h) && !heap_is_full(&h) && heap_size(&h) == 0);
    CHECK(!heap_pop(&h, &out) && !heap_peek(&h, &out));

    /* Ordering by f. */
    heap_push(&h, pt(0, 0), 0, 5);
    heap_push(&h, pt(1, 0), 0, 2);
    heap_push(&h, pt(2, 0), 0, 9);
    heap_push(&h, pt(3, 0), 0, 1);
    heap_push(&h, pt(4, 0), 0, 7);
    CHECK(heap_size(&h) == 5);
    CHECK(heap_peek(&h, &out) && out.f == 1 && heap_size(&h) == 5);
    const int expected_f[5] = {1, 2, 5, 7, 9};
    for (int i = 0; i < 5; i++)
    {
        CHECK(heap_pop(&h, &out) && out.f == expected_f[i]);
    }
    CHECK(heap_is_empty(&h));

    heap_init(&h);
    heap_push(&h, pt(10, 0), 2, 10); // h = 8
    heap_push(&h, pt(11, 0), 6, 10); // h = 4
    heap_push(&h, pt(12, 0), 6, 10); // h = 4, inserted after 11
    heap_push(&h, pt(13, 0), 9, 10); // h = 1
    heap_push(&h, pt(14, 0), 6, 10); // h = 4, inserted last of the h=4 group
    const int expected_x[5] = {13, 11, 12, 14, 10};
    for (int i = 0; i < 5; i++)
    {
        CHECK(heap_pop(&h, &out) && out.cell.x == expected_x[i]);
    }

    heap_init(&h);
    for (int i = 0; i < HEAP_CAPACITY; i++)
    {
        CHECK(heap_push(&h, pt(i, 0), 0, i % 17));
    }
    CHECK(heap_is_full(&h) && heap_size(&h) == HEAP_CAPACITY);
    CHECK(!heap_push(&h, pt(-1, -1), 0, 0));
    CHECK(heap_size(&h) == HEAP_CAPACITY);
    int previous_f = -1;
    bool sorted = true;
    for (int i = 0; i < HEAP_CAPACITY; i++)
    {
        if (!heap_pop(&h, &out) || out.f < previous_f)
        {
            sorted = false;
        }
        previous_f = out.f;
    }
    CHECK(sorted && heap_is_empty(&h));

    static RefNode ref[20000];
    int n = 0, mismatches = 0;
    heap_init(&h);
    for (int step = 0; step < 20000; step++)
    {

        if ((heap_size(&h) < 3000 && rnd(5) < 3) || heap_is_empty(&h))
        {
            const int g = rnd(30), f = g + rnd(30);
            ref[n] = (RefNode){f, g, (unsigned int)n, true};
            if (!heap_push(&h, pt(n, 0), g, f))
            {
                mismatches++;
            }
            n++;
        }
        else
        { // pop
            const int best = ref_best(ref, n);
            if (!heap_pop(&h, &out) || out.cell.x != best || out.order != ref[best].order)
            {
                mismatches++;
            }
            ref[best].alive = false;
        }
    }
    while (!heap_is_empty(&h))
    { // drain
        const int best = ref_best(ref, n);
        if (!heap_pop(&h, &out) || out.cell.x != best)
        {
            mismatches++;
        }
        ref[best].alive = false;
    }
    CHECK(mismatches == 0);

    CHECK(!heap_push(NULL, pt(0, 0), 0, 0) && !heap_pop(NULL, &out) && !heap_peek(NULL, &out) && heap_is_empty(NULL));
}

static void test_manhattan(void)
{
    printf("manhattan distance and heuristic properties\n");
    CHECK(astar_manhattan_distance(pt(0, 0), pt(3, 4)) == 7);
    CHECK(astar_manhattan_distance(pt(3, 4), pt(0, 0)) == 7);
    CHECK(astar_manhattan_distance(pt(5, 5), pt(5, 5)) == 0);
    CHECK(astar_manhattan_distance(pt(2, 9), pt(2, 3)) == 6);
    CHECK(astar_manhattan_distance(pt(39, 0), pt(0, 29)) == 68);
    CHECK(astar_manhattan_distance(pt(-2, -3), pt(2, 3)) == 10);

    bool admissible = true, consistent = true;
    for (int i = 0; i < 40; i++)
    {
        Grid g;
        const int w = 3 + rnd(10), h = 3 + rnd(8);
        grid_init(&g, w, h);
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                if (rnd(100) < 25)
                {
                    g.cells[y][x] = CELL_OBSTACLE;
                }
            }
        }
        const GridPoint goal = pt(rnd(w), rnd(h));
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                const int d = oracle_distance(&g, pt(x, y), goal, NULL);
                if (d >= 0 && astar_manhattan_distance(pt(x, y), goal) > d)
                {
                    admissible = false;
                }
                GridPoint nb[GRID_NEIGHBOR_COUNT];
                const int count = grid_get_neighbors(&g, pt(x, y), nb);
                for (int k = 0; k < count; k++)
                {
                    if (astar_manhattan_distance(pt(x, y), goal) > 1 + astar_manhattan_distance(nb[k], goal))
                    {
                        consistent = false;
                    }
                }
            }
        }
    }
    CHECK(admissible);
    CHECK(consistent);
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

static void test_obstacles(void)
{
    printf("grid with obstacles\n");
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

static void test_multiple_routes(void)
{
    printf("multiple possible routes\n");
    Grid g;
    PathResult r;
    GridPoint s = pt(0, 0), t = pt(0, 0);
    grid_init(&g, 5, 3);
    CHECK(run_and_verify(&g, pt(0, 1), pt(4, 1), &r, 4));
    CHECK(run_and_verify(&g, pt(0, 0), pt(4, 2), &r, 6));
    const char *two[] = {"S.....", ".####.", "....G."};
    load_map(&g, two, 3, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, 6));
    const char *detour[] = {"S.#....", "..#.##.", "..#.#..", "....#.G", "######."};
    load_map(&g, detour, 5, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r, -1));
    printf("  detour map: optimal length=%d, Manhattan lower bound=%d\n",
           r.path_length, astar_manhattan_distance(s, t));
    CHECK(r.path_length > astar_manhattan_distance(s, t));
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
    CHECK(!r.path_found && r.path_length == 0 && r.visited_nodes == 16);
}

static void test_start_equals_target(void)
{
    printf("start == target\n");
    Grid g;
    PathResult r;
    grid_init(&g, 6, 6);
    CHECK(astar_find_path(&g, pt(3, 3), pt(3, 3), &r));
    CHECK(r.path_found && r.path_length == 0 && r.visited_nodes == 1);
    CHECK(grid_point_equals(r.path[0], pt(3, 3)));
    CHECK(path_is_valid(&g, pt(3, 3), pt(3, 3), &r));
}

static void test_target_near_boundaries(void)
{
    printf("target near grid boundaries\n");
    Grid g;
    PathResult r;
    grid_init(&g, 7, 5);
    const GridPoint targets[] = {pt(0, 0), pt(6, 0), pt(0, 4), pt(6, 4),
                                 pt(3, 0), pt(3, 4), pt(0, 2), pt(6, 2)};
    for (size_t i = 0; i < sizeof targets / sizeof targets[0]; i++)
    {
        const int d = astar_manhattan_distance(pt(3, 2), targets[i]);
        CHECK(run_and_verify(&g, pt(3, 2), targets[i], &r, d));
        CHECK(run_and_verify(&g, targets[i], pt(3, 2), &r, d));
    }
    CHECK(!astar_find_path(&g, pt(-1, 0), pt(2, 2), &r) && !r.path_found);
    CHECK(!astar_find_path(&g, pt(2, 2), pt(7, 0), &r) && !r.path_found);
    CHECK(!astar_find_path(&g, pt(0, 5), pt(2, 2), &r));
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
    printf("larger grid (40x30)\n");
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

    grid_init(&g, GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    CHECK(run_and_verify(&g, pt(0, 0), pt(GRID_MAX_WIDTH - 1, GRID_MAX_HEIGHT - 1), &r, 68));
    printf("  open 40x30 corner to corner: length=%d visited=%d (cells=%d)\n",
           r.path_length, r.visited_nodes, GRID_MAX_CELLS);
    CHECK(run_and_verify(&g, pt(20, 15), pt(0, 29), &r, 34));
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

    grid_init(&g, 5, 5);
    g.cells[1][2] = g.cells[3][2] = g.cells[2][1] = g.cells[2][3] = CELL_OBSTACLE;
    CHECK(run_and_verify(&g, pt(2, 2), pt(0, 0), &r, -1));
    CHECK(!r.path_found && r.visited_nodes == 1);

    Grid copy = g;
    (void)astar_find_path(&g, pt(2, 2), pt(0, 0), &r);
    CHECK(memcmp(&copy, &g, sizeof g) == 0);
}

static void test_invalid_arguments(void)
{
    printf("invalid arguments\n");
    Grid g;
    PathResult r;
    grid_init(&g, 4, 4);
    CHECK(!astar_find_path(&g, pt(0, 0), pt(1, 1), NULL));
    CHECK(!astar_find_path(NULL, pt(0, 0), pt(1, 1), &r) && !r.path_found);
    PathfindingFunc fn = astar_find_path; /* interface compatibility */
    CHECK(fn(&g, pt(0, 0), pt(3, 3), &r) && r.path_length == 6 && path_is_valid(&g, pt(0, 0), pt(3, 3), &r));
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
        const int density = rnd(46);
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
           g_failures == failures_before ? "every path valid and optimal" : "MISMATCHES");
}

int main(void)
{
    test_heap();
    test_manhattan();
    test_direct_path();
    test_multiple_turns();
    test_obstacles();
    test_multiple_routes();
    test_blocked_target();
    test_start_equals_target();
    test_target_near_boundaries();
    test_unreachable();
    test_larger_grid();
    test_snake_specific_rules();
    test_invalid_arguments();
    test_random_grids();
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
