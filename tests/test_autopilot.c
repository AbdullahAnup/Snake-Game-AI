
#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"
#include "game.h"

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

#define TICK(g) game_update((g), GAME_MOVE_INTERVAL)

static int count_obstacles(const Game *g)
{
    int n = 0;
    for (int y = 0; y < g->grid.height; y++)
    {
        for (int x = 0; x < g->grid.width; x++)
        {
            if (g->grid.cells[y][x] == CELL_OBSTACLE)
            {
                n++;
            }
        }
    }
    return n;
}

static void test_defaults(void)
{
    printf("defaults\n");
    Game g;
    game_init(&g);
    CHECK(g.autopilot);
    CHECK(g.obstacle_segments == GAME_OBSTACLE_SEGMENTS);
    CHECK(count_obstacles(&g) > 0);
    CHECK(autopilot_algorithm_name() != NULL);
    printf("  algorithm: %s\n", autopilot_algorithm_name());
}

static void test_detours_around_wall(void)
{
    printf("walks around an obstacle wall to reach the food\n");
    Game g;
    game_init(&g);
    g.obstacle_segments = 0;
    game_restart(&g);
    for (int y = 6; y <= 14; y++)
    {
        g.grid.cells[y][18] = CELL_OBSTACLE;
    }
    g.food = (GridPoint){22, 10};

    bool hit_obstacle = false;
    for (int i = 0; i < 80 && g.score == 0 && g.status == GAME_STATUS_RUNNING; i++)
    {
        TICK(&g);
        const GridPoint h = g.snake.body[0];
        if (g.grid.cells[h.y][h.x] == CELL_OBSTACLE)
        {
            hit_obstacle = true;
        }
    }
    CHECK(!hit_obstacle);
    CHECK(g.status == GAME_STATUS_RUNNING);
    CHECK(g.score == 1);
}

static void test_finds_gap(void)
{
    printf("finds the single gap in a wall\n");
    Game g;
    game_init(&g);
    g.obstacle_segments = 0;
    game_restart(&g);
    for (int y = 0; y < GRID_HEIGHT; y++)
    {
        if (y != 3)
        {
            g.grid.cells[y][18] = CELL_OBSTACLE;
        }
    }
    g.food = (GridPoint){25, 15};
    for (int i = 0; i < 120 && g.score == 0 && g.status == GAME_STATUS_RUNNING; i++)
    {
        TICK(&g);
    }
    CHECK(g.status == GAME_STATUS_RUNNING);
    CHECK(g.score == 1);
}

static void test_obstacle_layouts(void)
{
    printf("obstacle layouts (500 random rounds)\n");
    Game g;
    game_init(&g);
    const GridPoint start = {GRID_WIDTH / 2, GRID_HEIGHT / 2};
    int empty_boards = 0, bad_zone = 0, disconnected = 0, bad_food = 0, bad_snake = 0, on_border = 0;

    for (int round = 0; round < 500; round++)
    {
        game_restart(&g);
        if (count_obstacles(&g) == 0)
        {
            empty_boards++;
        }
        for (int y = 0; y < g.grid.height; y++)
        {
            for (int x = 0; x < g.grid.width; x++)
            {
                if (g.grid.cells[y][x] != CELL_OBSTACLE)
                {
                    continue;
                }
                if (abs(x - start.x) <= 6 && abs(y - start.y) <= 3)
                {
                    bad_zone++;
                }
                if (x == 0 || y == 0 || x == g.grid.width - 1 || y == g.grid.height - 1)
                {
                    on_border++;
                }
            }
        }
        if (grid_count_reachable(&g.grid, start) != grid_count_walkable(&g.grid))
        {
            disconnected++;
        }
        if (g.grid.cells[g.food.y][g.food.x] == CELL_OBSTACLE || snake_occupies(&g.snake, g.food))
        {
            bad_food++;
        }
        for (int i = 0; i < g.snake.length; i++)
        {
            if (g.grid.cells[g.snake.body[i].y][g.snake.body[i].x] == CELL_OBSTACLE)
            {
                bad_snake++;
            }
        }
    }
    CHECK(empty_boards == 0);
    CHECK(bad_zone == 0);
    CHECK(on_border == 0);
    CHECK(disconnected == 0);
    CHECK(bad_food == 0);
    CHECK(bad_snake == 0);
}

static void test_manual_obstacle_collision(void)
{
    printf("manual mode: crashing into an obstacle ends the game\n");
    Game g;
    game_init(&g);
    g.autopilot = false;
    g.obstacle_segments = 0;
    game_restart(&g);
    g.food = (GridPoint){0, 0};
    const GridPoint ahead = {g.snake.body[0].x + 1, g.snake.body[0].y};
    g.grid.cells[ahead.y][ahead.x] = CELL_OBSTACLE;
    TICK(&g);
    CHECK(g.status == GAME_STATUS_GAME_OVER);
    CHECK(g.snake.body[0].x == ahead.x - 1);
}

static void test_refuses_deadly_food(void)
{
    printf("does not eat food that would trap the snake\n");
    Game g;
    game_init(&g);
    g.obstacle_segments = 0;
    game_restart(&g);

    snake_init(&g.snake, (GridPoint){5, 10}, 3, DIR_RIGHT);
    g.grid.cells[9][6] = CELL_OBSTACLE;
    g.grid.cells[11][6] = CELL_OBSTACLE;
    g.grid.cells[10][7] = CELL_OBSTACLE;
    g.food = (GridPoint){6, 10};

    for (int i = 0; i < 300 && g.status == GAME_STATUS_RUNNING; i++)
    {
        TICK(&g);
    }
    CHECK(g.status == GAME_STATUS_RUNNING);
    CHECK(g.score == 0);
}

static void test_full_games(void)
{
    enum
    {
        GAMES = 20,
        MAX_TICKS = 8000,
        STALL_LIMIT = 1500
    };
    printf("full autopilot games (%d seeds, up to %d moves each)\n", GAMES, MAX_TICKS);

    int deaths = 0, stalls = 0, wins = 0, total_score = 0, min_score = 1 << 30, max_score = 0;
    static Game g;
    for (int seed = 1; seed <= GAMES; seed++)
    {
        SetRandomSeed((unsigned int)seed);
        game_init(&g);

        int since_food = 0, last_score = 0;
        for (int tick = 0; tick < MAX_TICKS && g.status == GAME_STATUS_RUNNING; tick++)
        {
            TICK(&g);
            since_food = (g.score != last_score) ? 0 : since_food + 1;
            last_score = g.score;
            if (since_food > STALL_LIMIT)
            {
                stalls++;
                break;
            }
        }
        if (g.status == GAME_STATUS_GAME_OVER)
        {
            deaths++;
        }
        if (g.status == GAME_STATUS_WON)
        {
            wins++;
        }
        total_score += g.score;
        if (g.score < min_score)
        {
            min_score = g.score;
        }
        if (g.score > max_score)
        {
            max_score = g.score;
        }
    }
    printf("  deaths %d, long waits for food %d, wins %d, score min/avg/max = %d/%d/%d\n",
           deaths, stalls, wins, min_score, total_score / GAMES, max_score);
    CHECK(deaths == 0);
    CHECK(min_score >= 40);
}

int main(void)
{
    SetRandomSeed(12345u);
    test_defaults();
    test_detours_around_wall();
    test_finds_gap();
    test_obstacle_layouts();
    test_manual_obstacle_collision();
    test_refuses_deadly_food();
    test_full_games();
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
