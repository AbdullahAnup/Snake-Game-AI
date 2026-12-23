#include <time.h>
#include "raylib.h"
#include "common.h"
#include "game.h"

int main(void)
{
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Snake Game with Pathfinding AI");
    SetExitKey(KEY_ESCAPE);
    SetTargetFPS(TARGET_FPS);
    SetRandomSeed((unsigned int)time(NULL));

    Game game;
    game_init(&game);

    while (!WindowShouldClose())
    {
        game_handle_input(&game);
        game_update(&game, (double)GetFrameTime());

        BeginDrawing();
        game_draw(&game);
        EndDrawing();
    }

    game_shutdown(&game);
    CloseWindow();
    return 0;
}
