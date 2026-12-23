
#include "test_common.h"
#include "bfs.h"
#include "dfs.h"
#include "astar.h"

#define REPEATS 500
#define MAX_CASES 20

typedef struct Case
{
    char name[40];
    Grid grid;
    GridPoint start, goal;
} Case;

static Case g_cases[MAX_CASES];
static int g_case_count = 0;

static Case *new_case(const char *name, int w, int h)
{
    Case *c = &g_cases[g_case_count++];
    snprintf(c->name, sizeof c->name, "%s", name);
    grid_init(&c->grid, w, h);
    return c;
}

static void add_map(const char *name, const char *const *rows, int h)
{
    Case *c = new_case(name, (int)strlen(rows[0]), h);
    load_map(&c->grid, rows, h, &c->start, &c->goal);
}

static void build_cases(void)
{
    const char *direct[] = {"S...G"};
    const char *turns[] = {"S#...", ".#.#.", ".#.#.", "...#G", "##..."};
    const char *obst[] = {"S..#.", "...#.", "...#G", "....."};
    const char *blocked[] = {"S....", "....#", "...#G", "....#"};
    const char *unreach[] = {"S.#..", "..#..", "..#.G"};
    const char *twopaths[] = {"S.....", ".####.", "....G."};
    add_map("direct path", direct, 1);
    add_map("multiple turns", turns, 5);
    add_map("obstacles", obst, 4);
    add_map("blocked target", blocked, 4);
    add_map("unreachable (split)", unreach, 3);
    add_map("two corridors", twopaths, 3);

    Case *c = new_case("start == target", 6, 6);
    c->start = c->goal = pt(3, 3);

    c = new_case("open 5x3, straight line", 5, 3);
    c->start = pt(0, 1);
    c->goal = pt(4, 1);

    c = new_case("open 10x10 corner-corner", 10, 10);
    c->start = pt(0, 0);
    c->goal = pt(9, 9);

    c = new_case("open 30x20 snake start", 30, 20);
    c->start = pt(15, 10);
    c->goal = pt(3, 4);

    c = new_case("open 40x30 corner-corner", GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    c->start = pt(0, 0);
    c->goal = pt(GRID_MAX_WIDTH - 1, GRID_MAX_HEIGHT - 1);

    c = new_case("serpentine 40x30", GRID_MAX_WIDTH, GRID_MAX_HEIGHT);
    for (int y = 1; y < GRID_MAX_HEIGHT; y += 2)
    {
        const int gap = (((y - 1) / 2) % 2 == 0) ? GRID_MAX_WIDTH - 1 : 0;
        for (int x = 0; x < GRID_MAX_WIDTH; x++)
        {
            if (x != gap)
            {
                c->grid.cells[y][x] = CELL_OBSTACLE;
            }
        }
    }
    c->start = pt(0, 0);
    c->goal = pt(0, 28);

    const char *detour[] = {"S.#....", "..#.##.", "..#.#..", "....#.G", "######."};
    add_map("detour around walls", detour, 5);

    c = new_case("C-shaped wall 30x20", 30, 20);
    for (int y = 5; y <= 14; y++)
    {
        c->grid.cells[y][20] = CELL_OBSTACLE;
    }
    for (int x = 12; x <= 20; x++)
    {
        c->grid.cells[5][x] = CELL_OBSTACLE;
        c->grid.cells[14][x] = CELL_OBSTACLE;
    }
    c->start = pt(16, 10);
    c->goal = pt(26, 10);

    c = new_case("random 30x20, 20% walls", 30, 20);
    for (int y = 0; y < 20; y++)
    {
        for (int x = 0; x < 30; x++)
        {
            if (rnd(100) < 20)
            {
                c->grid.cells[y][x] = CELL_OBSTACLE;
            }
        }
    }
    c->start = pt(1, 1);
    c->goal = pt(28, 18);
    c->grid.cells[1][1] = c->grid.cells[18][28] = CELL_EMPTY;
}

static double average_time_ms(PathfindingFunc fn, const Case *c, PathResult *last)
{
    double total = 0.0;
    for (int i = 0; i < REPEATS; i++)
    {
        (void)fn(&c->grid, c->start, c->goal, last);
        total += last->execution_time_ms;
    }
    return total / REPEATS;
}

int main(void)
{
    build_cases();

    printf("BFS vs DFS vs A* (same grids; time = average of %d runs, no rendering)\n", REPEATS);
    printf("columns: B = BFS, D = DFS, A = A*\n\n");
    printf("%-26s %-5s | %-15s | %-17s | %-22s\n", "case", "found", "length B/D/A", "visited B/D/A", "time ms B/D/A");
    printf("---------------------------+-------+-----------------+-------------------+-----------------------\n");

    int found_cases = 0, dfs_longer = 0, astar_equal_bfs = 0;
    double sum_len[3] = {0, 0, 0}, sum_vis[3] = {0, 0, 0};
    for (int i = 0; i < g_case_count; i++)
    {
        const Case *c = &g_cases[i];
        PathResult b, d, a;
        const double tb = average_time_ms(bfs_find_path, c, &b);
        const double td = average_time_ms(dfs_find_path, c, &d);
        const double ta = average_time_ms(astar_find_path, c, &a);
        const int oracle = oracle_distance(&c->grid, c->start, c->goal, NULL);

        CHECK(b.path_found == d.path_found && b.path_found == a.path_found);
        CHECK(b.path_found == (oracle >= 0));
        if (b.path_found)
        {
            CHECK(path_is_valid(&c->grid, c->start, c->goal, &b));
            CHECK(path_is_valid(&c->grid, c->start, c->goal, &d));
            CHECK(path_is_valid(&c->grid, c->start, c->goal, &a));
            CHECK(b.path_length == oracle);
            CHECK(a.path_length == oracle);
            CHECK(d.path_length >= oracle);
            found_cases++;
            if (d.path_length > oracle)
            {
                dfs_longer++;
            }
            if (a.path_length == b.path_length)
            {
                astar_equal_bfs++;
            }
            sum_len[0] += b.path_length;
            sum_len[1] += d.path_length;
            sum_len[2] += a.path_length;
            sum_vis[0] += b.visited_nodes;
            sum_vis[1] += d.visited_nodes;
            sum_vis[2] += a.visited_nodes;
        }
        printf("%-26s %-5s | %4d/%4d/%-4d | %5d/%5d/%-5d | %.4f/%.4f/%.4f\n", c->name,
               b.path_found ? "yes" : "no", b.path_length, d.path_length, a.path_length,
               b.visited_nodes, d.visited_nodes, a.visited_nodes, tb, td, ta);
    }

    printf("\nPaths found in %d cases. A* length equal to BFS in %d of %d; DFS longer than optimal in %d.\n",
           found_cases, astar_equal_bfs, found_cases, dfs_longer);
    printf("Totals over the found cases   moves: BFS %.0f, DFS %.0f, A* %.0f   visited: BFS %.0f, DFS %.0f, A* %.0f\n",
           sum_len[0], sum_len[1], sum_len[2], sum_vis[0], sum_vis[1], sum_vis[2]);
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
