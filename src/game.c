#include "game.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"

#define MAX_FRAME_DELTA 0.25
#define SEGMENT_INSET 2
#define TITLE_FONT_SIZE 28
#define HINT_FONT_SIZE 14
#define SCORE_FONT_SIZE 22
#define OVERLAY_TITLE_SIZE 48
#define OVERLAY_TEXT_SIZE 22

#define OBSTACLE_MIN_LENGTH 2
#define OBSTACLE_MAX_LENGTH 5
#define OBSTACLE_PLACEMENT_TRIES 40

#define START_ZONE_HALF_WIDTH 6
#define START_ZONE_HALF_HEIGHT 3

static const Color COLOR_HUD_BG = {24, 28, 36, 255};
static const Color COLOR_TITLE = {120, 220, 130, 255};
static const Color COLOR_TEXT = {235, 238, 245, 255};
static const Color COLOR_TEXT_DIM = {140, 150, 165, 255};
static const Color COLOR_CELL_A = {34, 42, 54, 255};
static const Color COLOR_CELL_B = {38, 47, 60, 255};
static const Color COLOR_GRID_LINE = {0, 0, 0, 60};
static const Color COLOR_SNAKE_HEAD = {255, 214, 74, 255};
static const Color COLOR_SNAKE_BODY_A = {76, 201, 112, 255};
static const Color COLOR_SNAKE_BODY_B = {56, 170, 92, 255};
static const Color COLOR_FOOD = {235, 64, 52, 255};
static const Color COLOR_FOOD_SHINE = {255, 190, 180, 255};
static const Color COLOR_GAME_OVER = {235, 80, 70, 255};
static const Color COLOR_OBSTACLE_EDGE = {92, 100, 116, 255};
static const Color COLOR_OBSTACLE_FILL = {128, 138, 156, 255};
static const Color COLOR_PATH = {255, 255, 255, 255};

static bool cell_is_free(const Game *game, GridPoint cell)
{
    return game->grid.cells[cell.y][cell.x] == CELL_EMPTY &&
           !snake_occupies(&game->snake, cell);
}

static bool spawn_food(Game *game)
{
    const int width = game->grid.width;
    const int height = game->grid.height;

    int free_cells = 0;
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            if (cell_is_free(game, (GridPoint){x, y}))
            {
                free_cells++;
            }
        }
    }
    if (free_cells == 0)
    {
        return false;
    }

    int target = GetRandomValue(0, free_cells - 1);
    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            const GridPoint cell = {x, y};
            if (!cell_is_free(game, cell))
            {
                continue;
            }
            if (target == 0)
            {
                game->food = cell;
                return true;
            }
            target--;
        }
    }
    return false;
}

static GridPoint snake_start_cell(void)
{
    return (GridPoint){GRID_WIDTH / 2, GRID_HEIGHT / 2};
}

static bool in_start_zone(GridPoint cell)
{
    const GridPoint start = snake_start_cell();
    return abs(cell.x - start.x) <= START_ZONE_HALF_WIDTH &&
           abs(cell.y - start.y) <= START_ZONE_HALF_HEIGHT;
}

static void place_obstacles(Game *game)
{
    Grid *grid = &game->grid;
    const GridPoint start = snake_start_cell();

    for (int piece = 0; piece < game->obstacle_segments; piece++)
    {
        for (int attempt = 0; attempt < OBSTACLE_PLACEMENT_TRIES; attempt++)
        {
            const bool horizontal = GetRandomValue(0, 1) == 0;
            const int length = GetRandomValue(OBSTACLE_MIN_LENGTH, OBSTACLE_MAX_LENGTH);
            const int x0 = GetRandomValue(1, grid->width - 2);
            const int y0 = GetRandomValue(1, grid->height - 2);

            GridPoint cells[OBSTACLE_MAX_LENGTH];
            bool fits = true;
            for (int i = 0; i < length && fits; i++)
            {
                cells[i] = (GridPoint){x0 + (horizontal ? i : 0), y0 + (horizontal ? 0 : i)};
                fits = cells[i].x <= grid->width - 2 &&
                       cells[i].y <= grid->height - 2 &&
                       !in_start_zone(cells[i]) &&
                       grid->cells[cells[i].y][cells[i].x] == CELL_EMPTY;
            }
            if (!fits)
            {
                continue;
            }

            for (int i = 0; i < length; i++)
            {
                grid->cells[cells[i].y][cells[i].x] = CELL_OBSTACLE;
            }
            if (grid_count_reachable(grid, start) == grid_count_walkable(grid))
            {
                break; /* accepted */
            }
            for (int i = 0; i < length; i++)
            { /* would split the board: undo */
                grid->cells[cells[i].y][cells[i].x] = CELL_EMPTY;
            }
        }
    }
}

static void steer_autopilot(Game *game)
{
    if (autopilot_plan_move(&game->grid, &game->snake, game->food, &game->plan))
    {
        snake_set_direction(&game->snake, game->plan.direction);
    }
}

static void game_step(Game *game)
{
    Snake *snake = &game->snake;

    if (snake_next_hits_wall(snake, game->grid.width, game->grid.height))
    {
        game->status = GAME_STATUS_GAME_OVER;
        return;
    }
    const GridPoint next = snake_next_head(snake);
    if (game->grid.cells[next.y][next.x] == CELL_OBSTACLE)
    {
        game->status = GAME_STATUS_GAME_OVER;
        return;
    }

    snake_move(snake);

    if (snake_check_self_collision(snake))
    {
        game->status = GAME_STATUS_GAME_OVER;
        return;
    }

    if (snake_check_food_collision(snake, game->food))
    {
        snake_grow(snake);
        game->score += GAME_SCORE_PER_FOOD;
        if (game->score > game->high_score)
        {
            game->high_score = game->score;
        }
        if (!spawn_food(game))
        {
            game->status = GAME_STATUS_WON;
        }
    }
}

void game_restart(Game *game)
{
    if (game == NULL)
    {
        return;
    }
    grid_init(&game->grid, GRID_WIDTH, GRID_HEIGHT);
    place_obstacles(game);

    snake_init(&game->snake, snake_start_cell(), GAME_START_LENGTH, DIR_RIGHT);
    autopilot_plan_init(&game->plan);

    game->status = GAME_STATUS_RUNNING;
    game->score = 0;
    game->move_timer = 0.0;
    (void)spawn_food(game);
}

void game_init(Game *game)
{
    if (game == NULL)
    {
        return;
    }
    game->high_score = 0;
    game->autopilot = true;
    game->obstacle_segments = GAME_OBSTACLE_SEGMENTS;
    game_restart(game);
}

void game_update(Game *game, double delta_seconds)
{
    if (game == NULL || game->status != GAME_STATUS_RUNNING)
    {
        return;
    }
    if (delta_seconds > MAX_FRAME_DELTA)
    {
        delta_seconds = MAX_FRAME_DELTA;
    }

    game->move_timer += delta_seconds;
    while (game->move_timer >= GAME_MOVE_INTERVAL &&
           game->status == GAME_STATUS_RUNNING)
    {
        game->move_timer -= GAME_MOVE_INTERVAL;
        if (game->autopilot)
        {
            steer_autopilot(game);
        }
        game_step(game);
    }
}

void game_shutdown(Game *game)
{
    (void)game;
}

void game_handle_input(Game *game)
{
    if (game == NULL)
    {
        return;
    }

    if (IsKeyPressed(KEY_R))
    {
        game_restart(game);
        return;
    }

    if (IsKeyPressed(KEY_SPACE))
    {
        if (game->status == GAME_STATUS_RUNNING)
        {
            game->status = GAME_STATUS_PAUSED;
        }
        else if (game->status == GAME_STATUS_PAUSED)
        {
            game->status = GAME_STATUS_RUNNING;
        }
    }

    if (IsKeyPressed(KEY_M))
    {
        game->autopilot = !game->autopilot;
        autopilot_plan_init(&game->plan);
    }

    if (game->status != GAME_STATUS_RUNNING || game->autopilot)
    {
        return;
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
    {
        snake_set_direction(&game->snake, DIR_UP);
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
    {
        snake_set_direction(&game->snake, DIR_DOWN);
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
    {
        snake_set_direction(&game->snake, DIR_LEFT);
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        snake_set_direction(&game->snake, DIR_RIGHT);
    }
}

static Rectangle cell_rect(GridPoint cell)
{
    return (Rectangle){(float)(cell.x * CELL_SIZE),
                       (float)(HUD_HEIGHT + cell.y * CELL_SIZE),
                       (float)CELL_SIZE, (float)CELL_SIZE};
}

static Vector2 cell_center(GridPoint cell)
{
    const Rectangle r = cell_rect(cell);
    return (Vector2){r.x + r.width / 2.0f, r.y + r.height / 2.0f};
}

static void draw_text_centered(const char *text, int center_x, int y,
                               int font_size, Color color)
{
    DrawText(text, center_x - MeasureText(text, font_size) / 2, y, font_size, color);
}

static void draw_hud(const Game *game)
{
    char buffer[64];

    DrawRectangle(0, 0, WINDOW_WIDTH, HUD_HEIGHT, COLOR_HUD_BG);
    DrawText("SNAKE GAME", 16, 8, TITLE_FONT_SIZE, COLOR_TITLE);

    if (!game->autopilot)
    {
        DrawText("Arrows/WASD: move   M: autopilot   SPACE: pause   R: restart   ESC: quit",
                 16, 40, HINT_FONT_SIZE, COLOR_TEXT_DIM);
        DrawText("MANUAL", 200, 14, SCORE_FONT_SIZE - 4, COLOR_TEXT);
    }
    else
    {
        DrawText("M: manual control   SPACE: pause   R: restart   ESC: quit",
                 16, 40, HINT_FONT_SIZE, COLOR_TEXT_DIM);
        const char *name = autopilot_algorithm_name();
        if (!game->plan.has_move)
        {
            snprintf(buffer, sizeof buffer, "AUTO (%s)", name);
        }
        else if (game->plan.toward_food)
        {
            snprintf(buffer, sizeof buffer, "AUTO (%s)  path %d  visited %d", name,
                     game->plan.path.path_length, game->plan.path.visited_nodes);
        }
        else
        {
            snprintf(buffer, sizeof buffer, "AUTO (%s)  no safe route: survival", name);
        }
        DrawText(buffer, 200, 14, SCORE_FONT_SIZE - 4, COLOR_TEXT);
    }

    snprintf(buffer, sizeof buffer, "Score: %d", game->score);
    DrawText(buffer, WINDOW_WIDTH - 16 - MeasureText(buffer, SCORE_FONT_SIZE),
             8, SCORE_FONT_SIZE, COLOR_TEXT);

    snprintf(buffer, sizeof buffer, "Best: %d", game->high_score);
    DrawText(buffer, WINDOW_WIDTH - 16 - MeasureText(buffer, HINT_FONT_SIZE + 2),
             36, HINT_FONT_SIZE + 2, COLOR_TEXT_DIM);
}

static void draw_board(const Game *game)
{
    for (int y = 0; y < game->grid.height; y++)
    {
        for (int x = 0; x < game->grid.width; x++)
        {
            const Color color = ((x + y) % 2 == 0) ? COLOR_CELL_A : COLOR_CELL_B;
            DrawRectangleRec(cell_rect((GridPoint){x, y}), color);
        }
    }

    for (int y = 0; y < game->grid.height; y++)
    {
        for (int x = 0; x < game->grid.width; x++)
        {
            if (game->grid.cells[y][x] != CELL_OBSTACLE)
            {
                continue;
            }
            Rectangle r = cell_rect((GridPoint){x, y});
            r.x += 1;
            r.y += 1;
            r.width -= 2;
            r.height -= 2;
            DrawRectangleRounded(r, 0.25f, 4, COLOR_OBSTACLE_EDGE);
            r.x += 3;
            r.y += 3;
            r.width -= 6;
            r.height -= 6;
            DrawRectangleRounded(r, 0.25f, 4, COLOR_OBSTACLE_FILL);
        }
    }

    for (int x = 0; x <= game->grid.width; x++)
    {
        DrawLine(x * CELL_SIZE, HUD_HEIGHT, x * CELL_SIZE, WINDOW_HEIGHT, COLOR_GRID_LINE);
    }
    for (int y = 0; y <= game->grid.height; y++)
    {
        DrawLine(0, HUD_HEIGHT + y * CELL_SIZE, WINDOW_WIDTH, HUD_HEIGHT + y * CELL_SIZE, COLOR_GRID_LINE);
    }
}

static void draw_food(const Game *game)
{
    const Vector2 c = cell_center(game->food);
    DrawCircleV(c, CELL_SIZE * 0.38f, COLOR_FOOD);
    DrawCircleV((Vector2){c.x - CELL_SIZE * 0.12f, c.y - CELL_SIZE * 0.12f},
                CELL_SIZE * 0.08f, COLOR_FOOD_SHINE);
}

static void draw_plan(const Game *game)
{
    if (!game->autopilot || !game->plan.toward_food)
    {
        return;
    }
    for (int i = 1; i < game->plan.path.path_length; i++)
    {
        DrawCircleV(cell_center(game->plan.path.path[i]), CELL_SIZE * 0.12f,
                    Fade(COLOR_PATH, 0.45f));
    }
}

static void draw_snake_head(const Snake *snake)
{
    Rectangle r = cell_rect(snake->body[0]);
    r.x += SEGMENT_INSET - 1;
    r.y += SEGMENT_INSET - 1;
    r.width -= 2 * (SEGMENT_INSET - 1);
    r.height -= 2 * (SEGMENT_INSET - 1);
    DrawRectangleRounded(r, 0.45f, 6, COLOR_SNAKE_HEAD);

    const GridPoint f = direction_offset(snake->direction);
    const Vector2 c = cell_center(snake->body[0]);
    for (int side = -1; side <= 1; side += 2)
    {
        const Vector2 eye = {
            c.x + f.x * CELL_SIZE * 0.18f + (-f.y) * side * CELL_SIZE * 0.20f,
            c.y + f.y * CELL_SIZE * 0.18f + (f.x) * side * CELL_SIZE * 0.20f};
        DrawCircleV(eye, CELL_SIZE * 0.11f, WHITE);
        DrawCircleV(eye, CELL_SIZE * 0.05f, BLACK);
    }
}

static void draw_snake(const Snake *snake)
{

    for (int i = snake->length - 1; i >= 1; i--)
    {
        Rectangle r = cell_rect(snake->body[i]);
        r.x += SEGMENT_INSET;
        r.y += SEGMENT_INSET;
        r.width -= 2 * SEGMENT_INSET;
        r.height -= 2 * SEGMENT_INSET;
        DrawRectangleRounded(r, 0.35f, 6, (i % 2 == 0) ? COLOR_SNAKE_BODY_A : COLOR_SNAKE_BODY_B);
    }
    draw_snake_head(snake);
}

static void draw_overlay(const char *title, Color title_color,
                         const char *line1, const char *line2)
{
    const int cx = WINDOW_WIDTH / 2;
    const int cy = HUD_HEIGHT + BOARD_HEIGHT_PX / 2;

    DrawRectangle(0, HUD_HEIGHT, BOARD_WIDTH_PX, BOARD_HEIGHT_PX, Fade(BLACK, 0.65f));
    draw_text_centered(title, cx, cy - 60, OVERLAY_TITLE_SIZE, title_color);
    draw_text_centered(line1, cx, cy + 10, OVERLAY_TEXT_SIZE, COLOR_TEXT);
    if (line2 != NULL)
    {
        draw_text_centered(line2, cx, cy + 44, OVERLAY_TEXT_SIZE, COLOR_TEXT_DIM);
    }
}

void game_draw(const Game *game)
{
    if (game == NULL)
    {
        return;
    }
    char buffer[64];

    ClearBackground(COLOR_HUD_BG);
    draw_board(game);
    draw_plan(game);
    draw_food(game);
    draw_snake(&game->snake);
    draw_hud(game);

    switch (game->status)
    {
    case GAME_STATUS_PAUSED:
        draw_overlay("PAUSED", COLOR_TITLE, "Press SPACE to resume", NULL);
        break;
    case GAME_STATUS_GAME_OVER:
        snprintf(buffer, sizeof buffer, "Final score: %d", game->score);
        draw_overlay("GAME OVER", COLOR_GAME_OVER, buffer, "Press R to restart");
        break;
    case GAME_STATUS_WON:
        snprintf(buffer, sizeof buffer, "Final score: %d", game->score);
        draw_overlay("YOU WIN!", COLOR_SNAKE_HEAD, buffer, "Press R to restart");
        break;
    case GAME_STATUS_RUNNING:
        break;
    }
}
