# C-Chess

C-Chess is a port of [Python-Chess](https://www.github.com/bottledpepsi/Python-Chess) written in modern C++20, rendered with [SFML](https://www.sfml-dev.org/).

## Features

- Full chess rules with a move validation engine
- Time controls and game clocks
- Save/load games and PGN support
- Sound cues, animations and move arrows
- Customizable themes, board pieces and preferences
- Promotion, game-over and captured-piece overlays

## Requirements

- CMake 3.31+
- A C++20 compiler (MSVC, MinGW or Clang)
- Git (SFML 3.1 is fetched automatically at configure time)

## Building

```sh
cmake -B build
cmake --build build --config Release
```

On Windows with MinGW, `libwinpthread-1.dll` is copied next to the executable automatically. The `assets/` folder is copied beside the binary if present.