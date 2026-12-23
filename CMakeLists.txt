
cmake_minimum_required(VERSION 3.14)

# LANGUAGES C only: CMake will not enable a C++ compiler for this project.
project(SnakeGameAI VERSION 0.1.0 LANGUAGES C)

# ---- C11 enforcement -------------------------------------------------------
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Guard against accidental C++ configuration.
if(CMAKE_CXX_COMPILER_LOADED)
    message(FATAL_ERROR "This project is pure C. Do not enable C++.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Local raylib dependency -----------------------------------------------

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

if(EXISTS "${CMAKE_SOURCE_DIR}/external/raylib/CMakeLists.txt")
    add_subdirectory(external/raylib)
else()
    message(FATAL_ERROR
        "raylib source not found! "
        "Please extract raylib 5.5 into external/raylib/"
    )
endif()

# ---- Executable -------------------------------------------------------------

add_executable(${PROJECT_NAME}
    src/main.c
    src/game.c
    src/snake.c
    src/pathfinding.c
    src/autopilot.c
    src/queue.c
    src/stack.c
    src/min_heap.c
    src/bfs.c
    src/dfs.c
    src/astar.c
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Make assets/ available next to the executable.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
)

# ---- Optional unit tests ----------------------------------------------------

option(SNAKE_BUILD_TESTS "Build the headless unit tests" OFF)

if(SNAKE_BUILD_TESTS)
    enable_testing()

    # game.c uses the autopilot, so every game test links the algorithms too.
    set(GAME_TEST_SOURCES
        src/game.c
        src/snake.c
        src/pathfinding.c
        src/autopilot.c
        src/bfs.c
        src/dfs.c
        src/astar.c
        src/queue.c
        src/stack.c
        src/min_heap.c
    )

    add_executable(test_snake_game tests/test_snake_game.c ${GAME_TEST_SOURCES})
    add_executable(test_autopilot  tests/test_autopilot.c  ${GAME_TEST_SOURCES})

    foreach(game_test test_snake_game test_autopilot)
        target_include_directories(${game_test} PRIVATE
            ${CMAKE_SOURCE_DIR}/include
        )
        target_link_libraries(${game_test} PRIVATE raylib)
    endforeach()

    add_test(NAME snake_game COMMAND test_snake_game)
    add_test(NAME autopilot  COMMAND test_autopilot)

    # BFS tests
    add_executable(test_bfs
        tests/test_bfs.c
        src/bfs.c
        src/queue.c
        src/pathfinding.c
    )

    target_include_directories(test_bfs PRIVATE
        ${CMAKE_SOURCE_DIR}/include
    )

    # DFS tests
    add_executable(test_dfs
        tests/test_dfs.c
        src/dfs.c
        src/stack.c
        src/pathfinding.c
    )

    # A* tests
    add_executable(test_astar
        tests/test_astar.c
        src/astar.c
        src/min_heap.c
        src/pathfinding.c
    )

    # Algorithm comparison tests
    add_executable(test_compare
        tests/test_compare.c
        src/bfs.c
        src/dfs.c
        src/astar.c
        src/queue.c
        src/stack.c
        src/min_heap.c
        src/pathfinding.c
    )

    foreach(test_target test_bfs test_dfs test_astar test_compare)
        target_include_directories(${test_target} PRIVATE
            ${CMAKE_SOURCE_DIR}/include
        )

        if(MSVC)
            target_compile_options(${test_target} PRIVATE /W4)
        else()
            target_compile_options(${test_target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endforeach()

    add_test(NAME bfs COMMAND test_bfs)
    add_test(NAME dfs COMMAND test_dfs)
    add_test(NAME astar COMMAND test_astar)
    add_test(NAME bfs_dfs_astar_comparison COMMAND test_compare)
endif()
