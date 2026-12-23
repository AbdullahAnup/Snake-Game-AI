#ifndef AUTOPILOT_H
#define AUTOPILOT_H

#include <stdbool.h>
#include "common.h"
#include "snake.h"
#include "pathfinding.h"

#define AUTOPILOT_BFS 1
#define AUTOPILOT_DFS 2
#define AUTOPILOT_ASTAR 3

#ifndef AUTOPILOT_ALGORITHM
#define AUTOPILOT_ALGORITHM AUTOPILOT_ASTAR
#endif

typedef struct AutopilotPlan
{
    bool has_move;
    Direction direction;
    bool toward_food;
    PathResult path;
} AutopilotPlan;

const char *autopilot_algorithm_name(void);

void autopilot_plan_init(AutopilotPlan *plan);

bool autopilot_plan_move(const Grid *board, const Snake *snake, GridPoint food,
                         AutopilotPlan *plan);

#endif
