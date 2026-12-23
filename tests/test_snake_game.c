
#include <stdio.h>
#include "game.h"

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond) do { \
    g_checks++; \
    if (!(cond)) { g_failures++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } \
} while (0)


static void init_classic(Game *g)
{
    game_init(g);
    g->autopilot = false;
    g->obstacle_segments = 0;
    game_restart(g);
}

static void tick(Game *g) { game_update(g, GAME_MOVE_INTERVAL); }

static GridPoint head(const Game *g) { return g->snake.body[0]; }

static void test_initial_state(void)
{
    printf("initial state\n");
    Game g; init_classic(&g);
    CHECK(g.status == GAME_STATUS_RUNNING);
    CHECK(g.snake.length == GAME_START_LENGTH);
    CHECK(g.snake.direction == DIR_RIGHT);
    CHECK(head(&g).x == GRID_WIDTH / 2 && head(&g).y == GRID_HEIGHT / 2);
    CHECK(g.snake.body[1].x == head(&g).x - 1);
    CHECK(g.score == 0);
    CHECK(g.food.x >= 0 && g.food.x < GRID_WIDTH && g.food.y >= 0 && g.food.y < GRID_HEIGHT);
    CHECK(!snake_occupies(&g.snake, g.food));
}

static void test_timing(void)
{
    printf("movement timing\n");
    Game g; init_classic(&g);
    g.food = (GridPoint){ 0, 0 };
    GridPoint h = head(&g);
    game_update(&g, GAME_MOVE_INTERVAL / 2);
    CHECK(grid_point_equals(head(&g), h));            
    game_update(&g, GAME_MOVE_INTERVAL / 2);
    CHECK(head(&g).x == h.x + 1);                     
    game_update(&g, 100.0);                           
    CHECK(g.status == GAME_STATUS_RUNNING || g.status == GAME_STATUS_GAME_OVER);
}

static void test_four_directions(void)
{
    printf("four directions\n");
    Game g; init_classic(&g);
    g.food = (GridPoint){ 0, 0 };
    GridPoint h = head(&g);

    snake_set_direction(&g.snake, DIR_UP);    tick(&g);
    CHECK(head(&g).x == h.x && head(&g).y == h.y - 1);
    snake_set_direction(&g.snake, DIR_LEFT);  tick(&g);
    CHECK(head(&g).x == h.x - 1 && head(&g).y == h.y - 1);
    snake_set_direction(&g.snake, DIR_DOWN);  tick(&g);
    CHECK(head(&g).x == h.x - 1 && head(&g).y == h.y);
    snake_set_direction(&g.snake, DIR_RIGHT); tick(&g);
    CHECK(head(&g).x == h.x && head(&g).y == h.y);
    CHECK(g.status == GAME_STATUS_RUNNING);
}

static void test_no_reverse(void)
{
    printf("reverse prevention\n");
    Game g; init_classic(&g);
    g.food = (GridPoint){ 0, 0 };
    snake_set_direction(&g.snake, DIR_LEFT);          
    CHECK(g.snake.next_direction == DIR_RIGHT);
    tick(&g);
    CHECK(g.status == GAME_STATUS_RUNNING);

    
    snake_set_direction(&g.snake, DIR_UP);
    snake_set_direction(&g.snake, DIR_LEFT);
    CHECK(g.snake.next_direction == DIR_UP);
    tick(&g);
    CHECK(g.status == GAME_STATUS_RUNNING);
}

static void test_food_and_growth(void)
{
    printf("food collection and growth\n");
    Game g; init_classic(&g);
    GridPoint tail_before_move = g.snake.body[g.snake.length - 1];
    g.food = (GridPoint){ head(&g).x + 1, head(&g).y };
    tick(&g);
    CHECK(g.score == GAME_SCORE_PER_FOOD);
    CHECK(g.high_score == 1);
    CHECK(g.snake.length == GAME_START_LENGTH + 1);
    CHECK(grid_point_equals(g.snake.body[g.snake.length - 1], tail_before_move));
    CHECK(!snake_occupies(&g.snake, g.food));         
    CHECK(g.status == GAME_STATUS_RUNNING);
}

static void test_food_never_on_snake(void)
{
    printf("food spawn validity (2000 random restarts)\n");
    Game g; init_classic(&g);
    int bad = 0;
    for (int i = 0; i < 2000; i++) {
        game_restart(&g);
        if (snake_occupies(&g.snake, g.food) || g.food.x < 0 || g.food.x >= GRID_WIDTH ||
            g.food.y < 0 || g.food.y >= GRID_HEIGHT) {
            bad++;
        }
    }
    CHECK(bad == 0);
}

static void test_walls(void)
{
    printf("wall collisions\n");
    const Direction dirs[4]  = { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
    const GridPoint edge[4]  = { { 5, 0 }, { 5, GRID_HEIGHT - 1 }, { 0, 5 }, { GRID_WIDTH - 1, 5 } };
    for (int i = 0; i < 4; i++) {
        Game g; init_classic(&g);
        g.food = (GridPoint){ 10, 10 };
       
        snake_init(&g.snake, edge[i], 1, dirs[i]);
        tick(&g);
        CHECK(g.status == GAME_STATUS_GAME_OVER);
        CHECK(grid_point_equals(head(&g), edge[i]));  
    }
    
    Game g; init_classic(&g);
    g.food = (GridPoint){ 10, 10 };
    snake_init(&g.snake, (GridPoint){ GRID_WIDTH - 1, 5 }, 3, DIR_UP);
    tick(&g);
    CHECK(g.status == GAME_STATUS_RUNNING);
}

static void test_self_collision(void)
{
    printf("self collision\n");
    Game g; init_classic(&g);
    g.food = (GridPoint){ 0, 0 };
    g.snake.length = 5;
    g.snake.body[0] = (GridPoint){ 5, 5 };
    g.snake.body[1] = (GridPoint){ 6, 5 };
    g.snake.body[2] = (GridPoint){ 6, 6 };
    g.snake.body[3] = (GridPoint){ 5, 6 };
    g.snake.body[4] = (GridPoint){ 4, 6 };
    g.snake.direction = g.snake.next_direction = DIR_LEFT;
    snake_set_direction(&g.snake, DIR_DOWN);          
    tick(&g);
    CHECK(g.status == GAME_STATUS_GAME_OVER);

   
    Game h; init_classic(&h);
    h.food = (GridPoint){ 0, 0 };
    h.snake.length = 4;
    h.snake.body[0] = (GridPoint){ 5, 5 };
    h.snake.body[1] = (GridPoint){ 6, 5 };
    h.snake.body[2] = (GridPoint){ 6, 6 };
    h.snake.body[3] = (GridPoint){ 5, 6 };            
    h.snake.direction = h.snake.next_direction = DIR_LEFT;
    snake_set_direction(&h.snake, DIR_DOWN);
    tick(&h);
    CHECK(h.status == GAME_STATUS_RUNNING);
}

static void test_pause_and_restart(void)
{
    printf("pause / restart (logic level)\n");
    Game g; init_classic(&g);
    g.food = (GridPoint){ 0, 0 };
    g.status = GAME_STATUS_PAUSED;
    GridPoint h = head(&g);
    tick(&g);
    CHECK(grid_point_equals(head(&g), h));            
    g.status = GAME_STATUS_RUNNING;
    tick(&g);
    CHECK(head(&g).x == h.x + 1);

    g.score = 7; g.high_score = 7; g.status = GAME_STATUS_GAME_OVER;
    game_restart(&g);
    CHECK(g.status == GAME_STATUS_RUNNING);
    CHECK(g.score == 0 && g.high_score == 7);
    CHECK(g.snake.length == GAME_START_LENGTH);
    GridPoint h2 = head(&g);
    g.status = GAME_STATUS_GAME_OVER;
    tick(&g);
    CHECK(grid_point_equals(head(&g), h2));           
}


static void test_board_full(void)
{
    printf("board full -> win\n");
    enum { TOTAL = GRID_WIDTH * GRID_HEIGHT };
    static GridPoint path[TOTAL];
    for (int i = 0; i < TOTAL; i++) {
        int row = i / GRID_WIDTH, col = i % GRID_WIDTH;
        path[i] = (GridPoint){ (row % 2 == 0) ? col : GRID_WIDTH - 1 - col, row };
    }
    Game g; init_classic(&g);
    const int len = TOTAL - 2;                        
    g.snake.length = len;
    for (int i = 0; i < len; i++) { g.snake.body[i] = path[len - 1 - i]; }
    g.food = path[len];

    for (int step = 0; step < 2; step++) {
        GridPoint h = head(&g), n = path[len + step];
        Direction d = (n.x > h.x) ? DIR_RIGHT : (n.x < h.x) ? DIR_LEFT : DIR_DOWN;
        g.snake.direction = g.snake.next_direction = d;
        tick(&g);
        if (step == 0) {
            CHECK(g.status == GAME_STATUS_RUNNING);
            CHECK(grid_point_equals(g.food, path[len + 1]));  
            CHECK(g.snake.length == TOTAL - 1);
        }
    }
    CHECK(g.status == GAME_STATUS_WON);
    CHECK(g.snake.length == TOTAL);
}

int main(void)
{
    test_initial_state();
    test_timing();
    test_four_directions();
    test_no_reverse();
    test_food_and_growth();
    test_food_never_on_snake();
    test_walls();
    test_self_collision();
    test_pause_and_restart();
    test_board_full();
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
