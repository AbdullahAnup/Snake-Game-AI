# Snake Game with Pathfinding AI

CSE208 Algorithm course project. A classic Snake game written in pure C where
an AI can steer the snake using BFS, DFS, and A* pathfinding.

> **Status:** Phase 6 - the snake plays itself. An **A\*** autopilot steers it to the food, around randomly generated obstacles. BFS and DFS are still available (see "Autopilot" below). Press `M` to take over manually.

## Implemented Features
- 30x20 grid board (26 px cells), 60 FPS, snake moves every 0.12 s
- Snake with distinct head (with eyes) and alternating body colours
- Four-direction movement; 180-degree reversals are rejected (also for two key presses within one tick)
- Random food that can never spawn on the snake; score and session best score
- Snake grows by one segment per food
- Wall collision, self-collision and food collision
- Pause overlay, game-over screen, win screen if the board is filled
- Restart at any time (best score is kept)
- Headless unit tests for the game logic (optional build target)
- **Autopilot**: the snake moves and eats food by itself, steered by A* (`autopilot.c`)
- **Obstacles**: random wall pieces on every round; hitting one ends a manual game, the autopilot routes around them
- **BFS pathfinding module** (`bfs.c`, `queue.c`), tested independently from the game
- **DFS pathfinding module** (`dfs.c`, `stack.c`), tested independently
- **A\* pathfinding module** (`astar.c`, `min_heap.c`), tested independently
- BFS vs DFS vs A* comparison test (`tests/test_compare.c`)

## Controls
| Key | Action |
|-----|--------|
| M | Switch between autopilot (default) and manual control |
| Arrow keys / W A S D | Move up / left / down / right (manual mode only) |
| SPACE | Pause / resume |
| R | Restart |
| ESC | Quit |

## Objectives
- Apply graph-search algorithms (BFS, DFS, A*) to a real-time grid problem.
- Compare the algorithms by path length, nodes explored, and execution time.
- Practise modular C design with a clean separation of logic and rendering.

## Technologies
| Item | Choice |
|------|--------|
| Language | C11 |
| Graphics | raylib 5.x |
| Build system | CMake 3.14+ |
| Platform | Windows 11 (64-bit) |
| Editor | Visual Studio Code |

## Folder Structure
```
Snake-Game-AI/
├── assets/
│   ├── fonts/
│   └── images/
├── include/
│   ├── common.h
│   ├── game.h
│   ├── snake.h
│   ├── autopilot.h
│   ├── pathfinding.h
│   ├── queue.h
│   ├── stack.h
│   ├── min_heap.h
│   ├── bfs.h
│   ├── dfs.h
│   └── astar.h
├── src/
│   ├── main.c
│   ├── game.c
│   ├── snake.c
│   ├── autopilot.c
│   ├── pathfinding.c
│   ├── queue.c
│   ├── stack.c
│   ├── min_heap.c
│   ├── bfs.c
│   ├── dfs.c
│   └── astar.c
├── tests/
│   ├── test_snake_game.c
│   ├── test_autopilot.c
│   ├── test_bfs.c
│   ├── test_common.h
│   ├── test_dfs.c
│   ├── test_astar.c
│   └── test_compare.c
├── CMakeLists.txt
├── README.md
└── .gitignore
```

## File Descriptions
| File | Purpose |
|------|---------|
| `common.h` | Shared constants (grid size, cell size, window layout), `GridPoint` and `grid_point_equals`. Depends on nothing. |
| `main.c` | Entry point: opens the window, seeds the RNG once, runs input/update/draw loop, shuts down. Kept minimal. |
| `game.h/.c` | `Game` state and lifecycle: `game_init`, `game_restart`, `game_handle_input`, `game_update` (logic, takes delta time), `game_draw` (rendering, `const` access), `game_shutdown`. Food spawning, scoring, pause and game-over live here. |
| `autopilot.h/.c` | Turns a path from BFS / DFS / A* into the snake's next direction (`autopilot_plan_move`). Pure logic, no raylib. See "Autopilot" below. |
| `snake.h/.c` | `Snake` struct, `Direction`, movement, turn validation, growth and wall/self/food collision checks. No raylib. |
| `pathfinding.h/.c` | Shared `Grid`, `PathResult` (path + statistics), the `PathfindingFunc` signature, grid helpers, `grid_get_neighbors` (4-directional), `path_reconstruct` (parent links to path) and `pathfinding_now_ms` (high-resolution timer). |
| `queue.h/.c` | Array-based circular FIFO queue of grid points (`queue_enqueue`, `queue_dequeue`, `queue_is_empty`, `queue_is_full`). |
| `stack.h/.c` | Array-based LIFO stack of grid points (`stack_push`, `stack_pop`, `stack_peek`, `stack_is_empty`, `stack_is_full`). |
| `bfs.h/.c` | Breadth-First Search: `bfs_find_path` (shortest path). |
| `dfs.h/.c` | Depth-First Search: `dfs_find_path` (finds a path, **not** necessarily the shortest). |
| `min_heap.h/.c` | Array-based binary min-heap (A*'s open list): `heap_push`, `heap_pop`, `heap_peek`, `heap_is_empty`, `heap_is_full`. |
| `astar.h/.c` | A* Search: `astar_find_path` (shortest path, Manhattan distance heuristic) and `astar_manhattan_distance`. |
| `tests/test_snake_game.c` | Headless tests of snake and game logic (no window needed). |
| `tests/test_autopilot.c` | Headless tests of the autopilot and the obstacle generator: detours, single gaps, connected layouts, refusing deadly food, 20 whole games. |
| `tests/test_bfs.c` | Tests of the queue and BFS (no raylib, no window). |
| `tests/test_dfs.c` | Tests of the stack and DFS (no raylib, no window). |
| `tests/test_astar.c` | Tests of the min-heap, the Manhattan heuristic and A* (no raylib, no window). |
| `tests/test_compare.c` | Runs BFS, DFS and A* on the same grids and prints a comparison table. |
| `tests/test_common.h` | Helpers shared by the DFS and comparison tests (map loader, independent shortest-distance oracle, path validator). |

Dependency rule: `main -> game -> {autopilot, snake, pathfinding} -> common`, `autopilot -> {bfs, dfs, astar}`, and
`{bfs, dfs, astar} -> pathfinding -> common` (`bfs` also uses `queue`, `dfs` also uses `stack`, `astar` also uses `min_heap`; those helpers only depend on `common`). No header includes a "higher" one.

## Architecture Notes
- Dependency direction: `main -> game -> {autopilot, snake, pathfinding} -> common`; the algorithm modules depend only on `pathfinding`.
- Collision order per tick: wall and obstacle check (before moving, so the snake never leaves the board or enters an obstacle), move, self check, food check, grow.
- `game_update` receives the frame time, so game speed is independent of the frame rate.
- Only `main.c` and `game.c` use raylib; `snake.c` and `pathfinding.c` are pure logic.
- `Game.grid` stores the board size and the static obstacles (`CELL_OBSTACLE`). The snake body is *not* stored there; the autopilot adds it to a private copy of the grid for every search.

## Autopilot and Obstacles

### How the snake plays
Every snake tick (`game_update`), before the snake moves, `autopilot_plan_move()` is called:

1. **Search.** The chosen algorithm (A* by default) searches head -> food on a copy of the board in which obstacles and the snake body are blocked. The tail cell counts as free, because the tail leaves it on the next move. Only the first step of the path is used; the search is repeated every tick, so the snake reacts to the new food, its own movement and to a changed body.
2. **Safety check.** A *virtual* snake follows that path, eats the food, and must still be able to find a path to its own tail. If it could not, taking the food would close the snake into a dead end, so the path is rejected.
3. **Survival mode** (no safe route to the food right now; the HUD says so, and no route is drawn): among the moves after which the snake can still reach its tail, take the one that leaves the tail *farthest* away, so the snake keeps moving instead of circling in place until a safe route opens. If no move keeps the tail reachable, take the neighbour cell that opens the largest free area.

The white dots on the board are the path the algorithm is currently following; the HUD shows the algorithm, the path length and the number of visited nodes.

### Choosing the algorithm
One macro in `include/autopilot.h` decides which algorithm steers the snake. The default is A*. To switch, change it there or pass it on the compiler command line, e.g. `-DAUTOPILOT_ALGORITHM=AUTOPILOT_BFS`; with CMake: `cmake -S . -B build -DCMAKE_C_FLAGS=-DAUTOPILOT_ALGORITHM=AUTOPILOT_BFS`. All three share the `PathfindingFunc` interface, so nothing else changes.

| Algorithm | In the game |
|-----------|-------------|
| A* (default) | Shortest paths, few visited nodes. |
| BFS | Same path lengths as A*, visits more nodes. Plays equally well. |
| DFS | Works as a pathfinder but is a poor pilot: its paths wind through most of the board, so the safety check rejects almost all of them and the snake rarely eats. Useful to *see* the difference between the algorithms, not to play. |

### Obstacles
`game_restart()` places `GAME_OBSTACLE_SEGMENTS` (10) straight wall pieces of 2 to 5 cells. A piece is kept only if

- it stays one cell away from the outer border (no one-cell gaps along the edge),
- it is outside a box around the snake's starting position, and
- all free cells of the board are still connected afterwards, so the food can never be walled off.

Food never spawns on an obstacle. Set `game.obstacle_segments = 0` for an empty board.

### Known limitation
The autopilot never needs to die in normal play (the tests run hundreds of foods without a single crash), but it is not a perfect Snake solver. When the snake covers roughly 70 to 90 % of the board it can spend a long time circling safely until a route to the food becomes safe. Filling the whole board would need a Hamiltonian-cycle strategy, which is outside this project.

## BFS Module

### Interface
```c
bool bfs_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result);
```
- `grid`: board snapshot. `CELL_OBSTACLE` cells (walls, snake body) are blocked. The grid is only read.
- `start`: the snake head. It may be marked as an obstacle (the head is part of the body).
- `goal`: the food. It can always be entered, even if it is marked as an obstacle.
- Returns `true` if a path exists. `result` is always fully initialised.
- Memory: no heap allocation, no globals. The caller owns `PathResult`, nothing has to be freed.

### Path convention (`PathResult`)
| Field | Meaning |
|-------|---------|
| `path[0]` | start cell (snake head) |
| `path[1]` | the next cell to move to |
| `path[path_length]` | goal cell (food) |
| `path_length` | number of **moves** (cells - 1) |
| `path_found` | whether a path exists |
| `visited_nodes` | cells marked visited (start included; goal included when found) |
| `execution_time_ms` | search + path reconstruction only (no rendering) |

Special cases: `start == goal` gives `path_found = true`, `path_length = 0`, `visited_nodes = 1`.
No path gives `path_found = false` and `path_length = 0`; `visited_nodes` is then the number of cells reachable from the start.

### How it works
1. Mark the start visited and enqueue it.
2. Dequeue a cell and look at its neighbours in the fixed order UP, DOWN, LEFT, RIGHT.
3. A neighbour is skipped if it is visited or blocked. Otherwise it is marked visited (when enqueued, so no cell is queued twice), its **parent** is stored, and it is enqueued.
4. The search stops as soon as the goal is discovered, or ends with "unreachable" when the queue becomes empty.
5. Path reconstruction follows the parent links from the goal back to the start and writes them in start-to-goal order.

The queue is a circular array (`head` + `count`, index `(head + count) % capacity`), capacity = 1200 cells (the largest grid). BFS enqueues each cell at most once, so it cannot overflow.

### Complexity
Let V be the number of cells (vertices) and E the number of adjacent cell pairs (edges).
- **Time: O(V + E).** Each cell is enqueued and dequeued at most once, and each dequeue checks at most 4 neighbours.
- **Space: O(V).** Visited array, parent array and queue each hold at most V entries.
- On a W x H grid with 4-directional movement every cell has at most 4 neighbours, so `E = W(H-1) + H(W-1) < 2V`. The number of edges is therefore proportional to the number of cells and the time is simply O(V) = O(W*H).
- Shortest path: all moves cost 1 and BFS visits cells in non-decreasing distance order, so the first arrival at the goal is along a shortest path.

### Tests (`tests/test_bfs.c`)
Queue (FIFO order, empty/full, wrap-around, NULL safety) and BFS: direct path, multiple turns, obstacle avoidance, blocked target, start equals target, boundaries and corners, out-of-bounds input, unreachable target, a 40x30 serpentine maze (shortest path 574 moves), start/goal marked as obstacles, and 3000 random grids checked against an independent shortest-distance oracle. Each path is also validated (correct endpoints, adjacent cells, no blocked cells, no repeats).

## DFS Module

### Interface
```c
bool dfs_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result);
```
Identical interface, path convention and statistics to BFS (see above): `path[0]` is the start, `path[1]` the next move, `path[path_length]` the goal, `path_length` counts moves, and `visited_nodes` counts cells marked visited. The grid is read only, the start may be marked as an obstacle, the goal can always be entered, and nothing is allocated on the heap.

> **DFS does not guarantee the shortest path.** It follows one branch as deep as possible and only backtracks at dead ends, so its first path can be far longer and more winding than the optimum. The path it returns depends on the neighbour order UP, DOWN, LEFT, RIGHT. It does find a path whenever one exists.

### How it works (iterative, explicit stack)
1. Mark the start visited and push it.
2. Look at the cell on top of the stack. Each cell remembers which of its neighbours to try next, so it resumes where it left off.
3. If a neighbour is unvisited and enterable: mark it visited, store its parent, and push it (go deeper).
4. If the cell has no such neighbour left, pop it (backtrack).
5. Stop when the goal is discovered, or when the stack is empty (unreachable).
6. Reconstruct the path from the parent links, using the shared `path_reconstruct` function (A* will reuse it).

The stack holds the current branch. It is a fixed array (`top` index, -1 when empty) with capacity 1200 cells. A cell is pushed only once, when it is first discovered, so the stack can never hold more than V cells and cannot overflow.

### Complexity
Let V be the number of cells and E the number of adjacent cell pairs.
- **Time: O(V + E).** A cell is marked visited *before* it is pushed, and a visited cell is never pushed again, so each cell is pushed and popped at most once. Each cell's neighbour index never moves backwards, so its neighbours are scanned at most once in total (at most 4 checks per cell).
- **Space: O(V).** Visited, parent and next-neighbour arrays plus a stack of at most V cells.
- On a W x H grid with 4-directional movement `E = W(H-1) + H(W-1) < 2V`, so edges are proportional to cells and the time is O(V) = O(W*H), the same as BFS.

### BFS vs DFS (output of `test_compare` on Linux, average of 500 runs per search)
```
case                       found | len B/D   | visited B/D | time ms B/D
direct path                yes   |    4/4    |     5/5     | 0.0003/0.0003
multiple turns             yes   |    9/13   |    14/14    | 0.0008/0.0008
obstacles                  yes   |    8/14   |    15/15    | 0.0008/0.0016
blocked target             no    |    0/0    |    16/16    | 0.0009/0.0016
unreachable (split)        no    |    0/0    |     6/6     | 0.0004/0.0006
two corridors              yes   |    6/6    |    12/7     | 0.0007/0.0004
start == target            yes   |    0/0    |     1/1     | 0.0001/0.0001
open 5x3, straight line    yes   |    4/12   |    13/14    | 0.0006/0.0009
open 10x10 corner-corner   yes   |   18/90   |   100/91    | 0.0050/0.0052
open 30x20 snake start     yes   |   18/246  |   496/247   | 0.0238/0.0140
open 40x30 corner-corner   yes   |   68/1170 |  1200/1171  | 0.0613/0.0667
serpentine 40x30           yes   |  574/574  |   575/575   | 0.0403/0.0561
random 30x20, 20% walls    yes   |   44/196  |   474/367   | 0.0390/0.0303
```
(B = BFS, D = DFS; times vary between runs and machines.) What the numbers show:
- Both algorithms find a path in exactly the same cases, and when no path exists both explore every reachable cell.
- BFS always returns the shortest path. DFS matched it in 4 of 11 cases and was longer in the other 7 (2325 total moves versus 753 for BFS).
- DFS sometimes visits fewer cells (for example 247 versus 496 on the 30x20 board) because it can reach the goal without exploring everything around the start, but it can also visit about as many (the 10x10 and 40x30 open grids). Visited count and path length are different measures.
- The times are in the microsecond range and differ little between the two algorithms. They should be re-measured on the target machine.

## A* Module

### Interface
```c
bool astar_find_path(const Grid *grid, GridPoint start, GridPoint goal, PathResult *result);
int  astar_manhattan_distance(GridPoint a, GridPoint b);
```
Same interface, path convention and statistics as BFS and DFS (`path[0]` is the start, `path[1]` the next move, `path[path_length]` the goal, `path_length` counts moves). The grid is read only, the start may be marked as an obstacle, the goal can always be entered, and nothing is allocated on the heap (the open list lives in a fixed array on the stack, about 100 KB, so A* needs roughly 110 KB of stack in total).

### Cost function
`f(n) = g(n) + h(n)`
- `g(n)`: actual cost from the start, 1 per move.
- `h(n)`: Manhattan distance `|x1 - x2| + |y1 - y2|`.
- `f(n)`: estimated cost of the best path through `n`. The open list always expands the node with the smallest `f`. Ties are broken by the smaller `h` (closer to the goal), then by insertion order (FIFO), so results are deterministic.

### Why Manhattan distance
- Moves are 4-directional with cost 1, so a path needs at least `|dx| + |dy|` moves and walls can only make it longer. The heuristic never overestimates: it is **admissible**, which guarantees an optimal path.
- One move changes `|dx| + |dy|` by exactly 1, so `h(a) <= 1 + h(b)` for neighbouring cells: it is also **consistent**. A consistent heuristic means a cell's `g` is already the cheapest possible the first time it is expanded, so cells are never reopened, and the first time the goal is taken off the open list the path is shortest.
- Euclidean distance would also be admissible but weaker (more cells expanded), and a diagonal metric would be wrong because diagonal moves are not allowed.
- The code still re-queues a cell whenever it finds a cheaper route, so it would stay correct even for a heuristic that is only admissible.

### How it works
1. Every cell has a state: unseen, open or closed, plus its `g` cost (infinity when unseen) and a parent link. Push the start with `f = h(start)`.
2. Pop the entry with the lowest `f`. If it is outdated (a cheaper route to that cell was found after it was inserted) skip it. This "lazy deletion" replaces a decrease-key operation.
3. If the popped cell is the goal, stop. The goal test happens when the goal is **expanded**, not when it is first discovered, because stopping earlier would lose optimality.
4. Otherwise close the cell. For each enterable neighbour compute `g + 1`. If that is better than the neighbour's stored `g`, update `g` and the parent and push the neighbour with its new `f`.
5. If the heap runs empty the goal is unreachable.
6. The path is rebuilt from the parent links with the shared `path_reconstruct` function.

### Priority queue (binary min-heap)
A plain array where the children of index `i` are `2i+1` and `2i+2`. `push` appends and sifts the node up, `pop` moves the last node to the root and sifts it down, both O(log n). Capacity is `4 * cells + 1` (with a consistent heuristic each directed edge relaxes at most once, so there are at most 4 inserts per cell). A push onto a full heap fails safely instead of writing out of bounds.

### Statistics definition
`visited_nodes` means **discovered cells**, the same as BFS and DFS: cells that entered the open list at least once, counted once even if their `g` improves later (start included, goal included when found). One difference: BFS and DFS stop when the goal is *discovered*, while A* must stop when it is *expanded*, so A* can discover a few more frontier cells than the stopping rule alone would suggest.

### Complexity
Let V be the number of cells and E the number of adjacent cell pairs.
- **Time: O((V + E) log V).** Each heap operation is O(log n) with n at most 4V + 1, which is O(log V). With a consistent heuristic every cell is expanded once and every directed edge relaxes at most once, so there are O(V + E) heap operations. On a grid E < 2V, so this is **O(V log V)**. It is a worst case; with a good heuristic A* expands far fewer cells than BFS.
- **Space: O(V).** State, `g`-cost and parent arrays plus a heap of at most 4V + 1 entries.
- **Why a heap:** picking the smallest `f` from an unsorted list costs O(n) per expansion, O(V^2) overall. The heap keeps both insert and extract-min at O(log n), is stored in a simple array (no pointers) and needs no decrease-key.

### BFS vs DFS vs A* (output of `test_compare` on Linux, average of 500 runs per search)
```
case                       found | length B/D/A    | visited B/D/A     | time ms B/D/A         
---------------------------+-------+-----------------+-------------------+-----------------------
direct path                yes   |    4/   4/4    |     5/    5/5     | 0.0005/0.0006/0.0007
multiple turns             yes   |    9/  13/9    |    14/   14/12    | 0.0015/0.0015/0.0017
obstacles                  yes   |    8/  14/8    |    15/   15/15    | 0.0014/0.0015/0.0025
blocked target             no    |    0/   0/0    |    16/   16/16    | 0.0015/0.0025/0.0031
unreachable (split)        no    |    0/   0/0    |     6/    6/6     | 0.0006/0.0009/0.0009
two corridors              yes   |    6/   6/6    |    12/    7/8     | 0.0011/0.0008/0.0012
start == target            yes   |    0/   0/0    |     1/    1/1     | 0.0001/0.0001/0.0003
open 5x3, straight line    yes   |    4/  12/4    |    13/   14/13    | 0.0011/0.0015/0.0014
open 10x10 corner-corner   yes   |   18/  90/18   |   100/   91/35    | 0.0093/0.0078/0.0030
open 30x20 snake start     yes   |   18/ 246/18   |   496/  247/55    | 0.0272/0.0168/0.0056
open 40x30 corner-corner   yes   |   68/1170/68   |  1200/ 1171/135   | 0.0723/0.0785/0.0171
serpentine 40x30           yes   |  574/ 574/574  |   575/  575/575   | 0.0445/0.0473/0.0571
detour around walls        yes   |   15/  15/15   |    19/   19/20    | 0.0017/0.0014/0.0020
C-shaped wall 30x20        yes   |   30/ 224/30   |   546/  478/151   | 0.0408/0.0449/0.0179
random 30x20, 20% walls    yes   |   44/ 196/44   |   474/  367/167   | 0.0365/0.0362/0.0259

Paths found in 13 cases. A* length equal to BFS in 13 of 13; DFS longer than optimal in 8.
Totals over the found cases   moves: BFS 798, DFS 2564, A* 798   visited: BFS 3470, DFS 3004, A* 1192
```
What the numbers show (times vary between runs and machines; they are in microseconds):
- All three algorithms find a path in exactly the same cases, and when none exists all three explore every reachable cell.
- BFS and A* always return a path of the optimal length (equal in every found case here). DFS is longer than optimal in most cases.
- A* with Manhattan distance discovers far fewer cells than BFS when the goal lies in the open and the heuristic points the right way (for example 135 versus 1200 on the open 40x30 grid, 55 versus 496 on the 30x20 board). In a maze with a single corridor there is nothing for the heuristic to prune, so all three are about equal. When walls make the straight direction misleading (the C-shaped wall, the detour map) the advantage shrinks or disappears.
- A* does extra work per cell (heap operations), so it is not always faster in time even when it visits fewer cells, especially on tiny grids.

## Development Roadmap
1. Project skeleton and architecture (done)
2. Snake movement, food, collisions, keyboard play (**done**)
3. BFS (**done**)
4. DFS (**done**)
5. A* (**done**)
6. AI-controlled snake with obstacles (**done**: A* autopilot; BFS / DFS selectable at compile time; runtime algorithm menu still open)
7. Metrics display and comparison, menus, polish, report

## raylib Dependency
raylib is **not** assumed to be installed. `CMakeLists.txt` first looks for an
installed raylib (`find_package`); if none is found it downloads and builds
raylib 5.5 from GitHub using `FetchContent`. The first configure therefore
needs an internet connection and **Git**.

## Windows 11 Setup
Install:
1. **Git** - https://git-scm.com
2. **CMake 3.14+** - https://cmake.org (tick "Add to PATH")
3. A C compiler, either:
   - **MinGW-w64 / MSYS2** (GCC), e.g. `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja`, or
   - **Visual Studio 2022 Build Tools** with "Desktop development with C++".
4. **Visual Studio Code** with the extensions *C/C++* and *CMake Tools*.

## Build Instructions
MinGW (run in a terminal where `gcc` is on PATH):
```
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
.\build\SnakeGameAI.exe
```
Visual Studio toolchain (x64 Developer PowerShell):
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
.\build\Debug\SnakeGameAI.exe
```
Expected result: a 780x580 window with the playable Snake game.

Optional unit tests (headless):
```
cmake -S . -B build -DSNAKE_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
This builds and runs `test_bfs`, `test_dfs`, `test_astar`, `test_compare` and `test_snake_game`.
To see the BFS/DFS/A* comparison table, run `build/test_compare` (`build\Debug\test_compare.exe` with Visual Studio).

## How to Run
After building, run the executable from the `build` folder as shown above
(`.\build\SnakeGameAI.exe` for MinGW, `.\build\Debug\SnakeGameAI.exe` for Visual Studio).
Play with the arrow keys or WASD.

## VS Code
1. File > Open Folder > `Snake-Game-AI`.
2. Run **CMake: Select a Kit** and pick your GCC or MSVC x64 kit.
3. Run **CMake: Configure**, then **CMake: Build** (or press `F7`).
4. Run with **CMake: Run Without Debugging** (`Shift+F5`) or debug with `Ctrl+F5`.
5. `compile_commands.json` is generated, so IntelliSense finds `include/`.
