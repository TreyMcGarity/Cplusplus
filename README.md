# Goblin Chase (Console C++ Game)

A small C++ console game project with two playable prototypes:

- **Goblin Chase**: a grid-based chase/escape game with a start menu.
- **SideScroller Prototype**: a physics-based ASCII runner in `src/runner.cpp`.

The main executable target in this repo is **Goblin Chase**.

## Project Summary

Goblin Chase is a turn-based terminal game where you move a player (`@`) through a map, avoid goblins (`g`), and reach the exit (`E`).

- Map has boundary walls and patterned internal walls.
- Player moves with `W/A/S/D`.
- Goblins move each turn using a greedy Manhattan-distance step toward the player.
- Game ends on win (reach `E`) or loss (goblin catches player).

## Features

- Console menu (`Play` / `Quit`) with keyboard and mouse support (Windows console APIs).
- Randomized goblin placement at startup.
- Real-time board redraw each turn.
- Simple enemy pursuit behavior.
- Optional separate side-scroller prototype source (`src/runner.cpp`).

## Controls

### Menu

- Arrow keys / Tab: switch selection
- Enter: confirm selection
- Mouse click: click `Play` or `Quit`
- Esc: quit

### Goblin Chase gameplay

- `W`: move up
- `A`: move left
- `S`: move down
- `D`: move right
- `Q`: quit run

## Build and Run

## Option 1: VS Code bash

Run bash run-game.sh to run locally in bash terminal

## Option 1: VS Code build task (Windows, clang++)

A workspace task named **Build goblin_chase** is available.

If you run it manually, use:

```bash
"C:\Program Files\LLVM\bin\clang++.exe" -std=c++20 -g src/main.cpp src/Game.cpp src/Menu.cpp -I src -o goblin_chase.exe
```

Then run:

```bash
./goblin_chase.exe
```

## Option 2: CMake

This repository currently contains a file named `CMakeList.txt`.
CMake expects `CMakeLists.txt` (with a trailing `s`).

After renaming to `CMakeLists.txt`, build with:

```bash
cmake -S . -B build
cmake --build build
```

Then run the produced executable from `build`.

## Source Layout

- `src/main.cpp`
  - Entry point. Runs menu, then starts Goblin Chase.
- `src/Menu.h`, `src/Menu.cpp`
  - Windows console menu handling (keyboard + mouse input).
- `src/Game.h`, `src/Game.cpp`
  - Core game state, map generation, turn loop, rendering, enemy movement.
- `src/runner.cpp`
  - Separate side-scrolling ASCII prototype (not part of current `goblin_chase` build target).
- `CMakeList.txt`
  - CMake project definition (needs rename to `CMakeLists.txt` for standard CMake flow).

## Core Game Flow

1. Launch app.
2. Show menu (`runMenu`).
3. If `Play`, create `Game(20, 12, 6)`.
4. For each turn:
   - render board
   - read player input
   - move player (if valid)
   - move goblins toward player
   - check win/lose conditions
5. Show final message and exit.

## Notes and Known Issues

- Current CMake file name is non-standard: `CMakeList.txt` should be `CMakeLists.txt`.
- Current CMake target and provided task examples may omit `src/Menu.cpp`. If you see a linker error related to `runMenu`, include `src/Menu.cpp` in the build inputs.
- Menu code depends on Windows console APIs (`windows.h`), so behavior is Windows-specific.

## Future Improvements

- Add pathfinding upgrades for goblin AI (A* or BFS around walls).
- Add difficulty presets (map size, goblin count).
- Add score/time tracking.
- Add saveable high scores.
- Split shared utilities for cross-platform terminal input/output.
