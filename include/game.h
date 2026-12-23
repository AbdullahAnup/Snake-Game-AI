#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "snake.h"
#include "pathfinding.h"
#include "autopilot.h"

#define GAME_MOVE_INTERVAL 0.12 
#define GAME_START_LENGTH 3     
#define GAME_SCORE_PER_FOOD 1
#define GAME_OBSTACLE_SEGMENTS 10 

typedef enum GameStatus
{
    GAME_STATUS_RUNNING = 0,
    GAME_STATUS_PAUSED,
    GAME_STATUS_GAME_OVER,
    GAME_STATUS_WON /* the snake filled the whole board */
} GameStatus;

typedef struct Game
{
    GameStatus status;
    Snake snake;
    Grid grid;

    GridPoint food;
    int score;
    int high_score;
    double move_timer;
    bool autopilot;
    int obstacle_segments;
    AutopilotPlan plan;
} Game;

void game_init(Game *game);
void game_restart(Game *game);
void game_handle_input(Game *game);
void game_update(Game *game, double delta_seconds);
void game_draw(const Game *game);
void game_shutdown(Game *game);

#endif
