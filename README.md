# Cave Runner (C++98 Roguelike)

A tiny terminal roguelike with procedural cave generation, a win condition, and a persistent high-score log.

## Features
- Cellular Automata cave generator with largest-room selection
- Reachable exit placement (farthest BFS from spawn)
- Scoring for exploration + exit bonus; persistent `scores.txt`
- Simple controls: `w/a/s/d` move, `n` new map, `q` quit
- Pure C++98, single-file build

## Build & Run
```bash
# from repo root
make       # builds ./roguelike (uses g++, C++98 flags)
./roguelike
```
If `make` is unavailable, compile directly:
```bash
g++ -std=c++98 -Wall -Wextra -pedantic -O2 main.cpp -o roguelike
./roguelike
```

## How to Play
- Move with `w/a/s/d`
- Goal: reach the `>` exit tile to win
- Scoring: +5 first time on a tile, +1 revisits, +50 on exit
- Press `n` anytime to regenerate a new cave; `q` to quit
- High scores append to `scores.txt` in the working directory

## Tuning Map Generation
Edit the knobs in `main.cpp` near the top of `main()`:
- `width`, `height`: map size (default 64x24)
- `fillChance`: initial wall percentage (45 is a good start)
- `smoothSteps`: smoothing passes (5 default)
- `birthLimit`, `deathLimit`: CA rules (typical 4/4)

## Files
- `main.cpp` — game logic, generation, loop
- `Makefile` — build helper
- `scores.txt` — created at runtime for persistent scores (git-ignored recommended)

## Notes
- Requires an ANSI-capable terminal for screen clearing (`\033[2J\033[H`).
- Uses only the C++98 standard library; no external dependencies.
