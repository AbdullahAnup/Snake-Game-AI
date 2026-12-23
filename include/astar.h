#ifndef ASTAR_H
#define ASTAR_H

#include "pathfinding.h"


bool astar_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result);


int astar_manhattan_distance(GridPoint a, GridPoint b);

#endif 
