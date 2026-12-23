#ifndef DFS_H
#define DFS_H

#include "pathfinding.h"

bool dfs_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result);

#endif
