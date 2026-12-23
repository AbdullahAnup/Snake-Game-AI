#ifndef BFS_H
#define BFS_H

#include "pathfinding.h"

bool bfs_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result);

#endif
