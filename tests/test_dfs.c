
#include "test_common.h"
#include "dfs.h"
#include "stack.h"


static bool run_and_verify(const Grid *g, GridPoint start, GridPoint goal, PathResult *r)
{
    const bool found = dfs_find_path(g, start, goal, r);
    int reachable = 0;
    const int oracle = oracle_distance(g, start, goal, &reachable);
    bool ok = (found == r->path_found) && (found == (oracle >= 0)); 
    if (found) {
        ok = ok && path_is_valid(g, start, goal, r);
        ok = ok && r->path_length >= oracle;                        
        ok = ok && r->visited_nodes >= r->path_length + 1;          
        ok = ok && r->visited_nodes <= reachable;
    } else {
        ok = ok && r->path_length == 0 && r->visited_nodes == reachable; 
    }
    return ok && r->execution_time_ms >= 0.0;
}



static void test_stack(void)
{
    printf("stack\n");
    PointStack s;
    GridPoint out = pt(-1, -1);
    stack_init(&s);
    CHECK(stack_is_empty(&s) && !stack_is_full(&s) && stack_size(&s) == 0 && s.top == -1);
    CHECK(!stack_pop(&s, &out) && !stack_peek(&s, &out));     
    CHECK(out.x == -1 && out.y == -1);                        

    CHECK(stack_push(&s, pt(1, 1)) && s.top == 0);
    CHECK(stack_push(&s, pt(2, 2)) && s.top == 1);
    CHECK(stack_push(&s, pt(3, 3)) && s.top == 2);
    CHECK(stack_size(&s) == 3 && !stack_is_empty(&s));
    CHECK(stack_peek(&s, &out) && out.x == 3 && stack_size(&s) == 3); 
    CHECK(stack_pop(&s, &out) && out.x == 3);                  
    CHECK(stack_pop(&s, &out) && out.x == 2);
    CHECK(stack_pop(&s, &out) && out.x == 1);
    CHECK(stack_is_empty(&s) && s.top == -1);

    stack_init(&s);
    for (int i = 0; i < STACK_CAPACITY; i++) { CHECK(stack_push(&s, pt(i, 0))); }
    CHECK(stack_is_full(&s) && stack_size(&s) == STACK_CAPACITY && s.top == STACK_CAPACITY - 1);
    CHECK(!stack_push(&s, pt(-5, -5)));                        
    CHECK(stack_size(&s) == STACK_CAPACITY);
    CHECK(stack_peek(&s, &out) && out.x == STACK_CAPACITY - 1);
    for (int i = STACK_CAPACITY - 1; i >= 0; i--) { CHECK(stack_pop(&s, &out) && out.x == i); }
    CHECK(stack_is_empty(&s));

   
    bool ok = true;
    for (int i = 0; i < 5000; i++) {
        stack_push(&s, pt(i, 1)); stack_push(&s, pt(i, 2));
        if (!stack_pop(&s, &out) || out.y != 2) { ok = false; }
        if (!stack_pop(&s, &out) || out.y != 1) { ok = false; }
    }
    CHECK(ok && stack_is_empty(&s));

    CHECK(!stack_push(NULL, pt(0, 0)) && !stack_pop(NULL, &out) && !stack_peek(NULL, &out) && stack_is_empty(NULL));
}



static void test_direct_path(void)
{
    printf("direct path\n");
    const char *map[] = { "S...G" };
    Grid g; GridPoint s = pt(0, 0), t = pt(0, 0); PathResult r;
    load_map(&g, map, 1, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r));
    CHECK(r.path_length == 4);                                 
    for (int i = 0; i <= 4; i++) { CHECK(r.path[i].x == i && r.path[i].y == 0); }
    CHECK(r.path[1].x == 1);                                   
    CHECK(r.visited_nodes == 5);
}

static void test_multiple_turns(void)
{
    printf("path with multiple turns\n");
    const char *map[] = { "S#...", ".#.#.", ".#.#.", "...#G", "##..." };
    Grid g; GridPoint s = pt(0, 0), t = pt(0, 0); PathResult r;
    load_map(&g, map, 5, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r));
    CHECK(r.path_length >= 9);
}

static void test_obstacles(void)
{
    printf("grid with obstacles\n");
    const char *map[] = { "S..#.", "...#.", "...#G", "....." };
    Grid g; GridPoint s = pt(0, 0), t = pt(0, 0); PathResult r;
    load_map(&g, map, 4, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r));
    for (int i = 0; i <= r.path_length; i++) {
        CHECK(!(r.path[i].x == 3 && r.path[i].y < 3));         
    }
}

static void test_blocked_target(void)
{
    printf("completely blocked target\n");
    const char *map[] = { "S....", "....#", "...#G", "....#" };
    Grid g; GridPoint s = pt(0, 0), t = pt(0, 0); PathResult r;
    load_map(&g, map, 4, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r));
    CHECK(!r.path_found && r.path_length == 0 && r.visited_nodes == 16);
}

static void test_start_equals_target(void)
{
    printf("start == target\n");
    Grid g; PathResult r;
    grid_init(&g, 6, 6);
    CHECK(dfs_find_path(&g, pt(3, 3), pt(3, 3), &r));
    CHECK(r.path_found && r.path_length == 0 && r.visited_nodes == 1);
    CHECK(grid_point_equals(r.path[0], pt(3, 3)));
    CHECK(path_is_valid(&g, pt(3, 3), pt(3, 3), &r));
}

static void test_target_near_boundaries(void)
{
    printf("target near grid boundaries\n");
    Grid g; PathResult r;
    grid_init(&g, 7, 5);
    const GridPoint targets[] = { pt(0, 0), pt(6, 0), pt(0, 4), pt(6, 4),   
                                  pt(3, 0), pt(3, 4), pt(0, 2), pt(6, 2) }; 
    for (size_t i = 0; i < sizeof targets / sizeof targets[0]; i++) {
        CHECK(run_and_verify(&g, pt(3, 2), targets[i], &r));
        CHECK(run_and_verify(&g, targets[i], pt(3, 2), &r));   
    }
    CHECK(!dfs_find_path(&g, pt(-1, 0), pt(2, 2), &r) && !r.path_found);   
    CHECK(!dfs_find_path(&g, pt(2, 2), pt(7, 0), &r) && !r.path_found);
    CHECK(!dfs_find_path(&g, pt(0, 5), pt(2, 2), &r));
}

static void test_unreachable(void)
{
    printf("unreachable target (wall splits the grid)\n");
    const char *map[] = { "S.#..", "..#..", "..#.G" };
    Grid g; GridPoint s = pt(0, 0), t = pt(0, 0); PathResult r;
    load_map(&g, map, 3, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r));
    CHECK(!r.path_found && r.visited_nodes == 6);              
}

static void test_larger_grid(void)
{
    printf("larger grid (40x30)\n");
    Grid g; PathResult r;

   
    grid_init(&g, GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    for (int y = 1; y < GRID_MAX_HEIGHT; y += 2) {
        const int gap = (((y - 1) / 2) % 2 == 0) ? GRID_MAX_WIDTH - 1 : 0;
        for (int x = 0; x < GRID_MAX_WIDTH; x++) {
            if (x != gap) { g.cells[y][x] = CELL_OBSTACLE; }
        }
    }
    CHECK(run_and_verify(&g, pt(0, 0), pt(0, 28), &r));
    CHECK(r.path_length == 574);

  
    grid_init(&g, GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    CHECK(run_and_verify(&g, pt(0, 0), pt(GRID_MAX_WIDTH - 1, GRID_MAX_HEIGHT - 1), &r));
    printf("  open 40x30 corner to corner: dfs length=%d (shortest is 68), visited=%d\n",
           r.path_length, r.visited_nodes);
    CHECK(run_and_verify(&g, pt(20, 15), pt(0, 29), &r));
}

static void test_multiple_paths(void)
{
    printf("grid with multiple possible paths\n");
   
    Grid g; PathResult r;
    grid_init(&g, 5, 3);
    CHECK(run_and_verify(&g, pt(0, 1), pt(4, 1), &r));
    printf("  open 5x3: dfs length=%d, shortest=4\n", r.path_length);
    CHECK(r.path_length > 4);          
    const char *map[] = { "S.....", ".####.", "....G." };
    GridPoint s = pt(0, 0), t = pt(0, 0);
    load_map(&g, map, 3, &s, &t);
    CHECK(run_and_verify(&g, s, t, &r));
}

static void test_snake_specific_rules(void)
{
    printf("start/goal marked as obstacle (snake head / food cell)\n");
    Grid g; PathResult r;
    grid_init(&g, 5, 5);
    g.cells[2][2] = CELL_OBSTACLE;                             
    g.cells[4][4] = CELL_OBSTACLE;                             
    CHECK(run_and_verify(&g, pt(2, 2), pt(4, 4), &r));
    CHECK(r.path_found);

    grid_init(&g, 5, 5);                                       
    g.cells[1][2] = g.cells[3][2] = g.cells[2][1] = g.cells[2][3] = CELL_OBSTACLE;
    CHECK(run_and_verify(&g, pt(2, 2), pt(0, 0), &r));
    CHECK(!r.path_found && r.visited_nodes == 1);

    Grid copy = g;                                             
    (void)dfs_find_path(&g, pt(2, 2), pt(0, 0), &r);
    CHECK(memcmp(&copy, &g, sizeof g) == 0);
}

static void test_invalid_arguments(void)
{
    printf("invalid arguments\n");
    Grid g; PathResult r;
    grid_init(&g, 4, 4);
    CHECK(!dfs_find_path(&g, pt(0, 0), pt(1, 1), NULL));       
    CHECK(!dfs_find_path(NULL, pt(0, 0), pt(1, 1), &r) && !r.path_found);
    PathfindingFunc fn = dfs_find_path;                        
    CHECK(fn(&g, pt(0, 0), pt(3, 3), &r) && path_is_valid(&g, pt(0, 0), pt(3, 3), &r));
}

static void test_random_grids(void)
{
    printf("random grids vs oracle (3000 cases)\n");
    int failures_before = g_failures, found_count = 0, unreachable_count = 0;
    long long extra = 0;
    for (int i = 0; i < 3000; i++) {
        Grid g; PathResult r;
        const int w = 1 + rnd(GRID_MAX_WIDTH), h = 1 + rnd(GRID_MAX_HEIGHT);
        grid_init(&g, w, h);
        const int density = rnd(46);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                if (rnd(100) < density) { g.cells[y][x] = CELL_OBSTACLE; }
            }
        }
        const GridPoint s = pt(rnd(w), rnd(h)), t = pt(rnd(w), rnd(h));
        const bool ok = run_and_verify(&g, s, t, &r);
        CHECK(ok);
        if (!ok) { printf("  case %d: %dx%d start(%d,%d) goal(%d,%d)\n", i, w, h, s.x, s.y, t.x, t.y); }
        if (r.path_found) { found_count++; extra += r.path_length - oracle_distance(&g, s, t, NULL); }
        else { unreachable_count++; }
    }
    printf("  found=%d unreachable=%d, DFS paths were on average %.1f moves longer than optimal (%s)\n",
           found_count, unreachable_count, found_count ? (double)extra / found_count : 0.0,
           g_failures == failures_before ? "all valid, reachability matched oracle" : "MISMATCHES");
}

int main(void)
{
    test_stack();
    test_direct_path();
    test_multiple_turns();
    test_obstacles();
    test_blocked_target();
    test_start_equals_target();
    test_target_near_boundaries();
    test_unreachable();
    test_larger_grid();
    test_multiple_paths();
    test_snake_specific_rules();
    test_invalid_arguments();
    test_random_grids();
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
