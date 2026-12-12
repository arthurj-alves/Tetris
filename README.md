# Multiplayer Tetris – IN204 Project

A **Tetris** implementation written in **C++17**, developed for the **IN204 Object-Oriented Programming** course.

> Status: the core engine (`tetris_core`) and its unit tests are in place. The controller, networking, console runner and GUI are added module by module.
---

## Goals

- A reusable **single-player Tetris engine** (board, tetrominoes, scoring, levels).
- A clean **modular design**, where game rules are kept separate from the user interface and the networking code.
- A path to **network multiplayer** built on top of the same engine.

See [`docs/architecture.md`](docs/architecture.md) for the planned high-level architecture.

---

## Planned Modules

```
tetris_core      → gameplay rules and state
controller       → time-based control and input application
tetris_net       → networking and multiplayer orchestration
tetris_gui_sdl   → SDL2 + Dear ImGui user interface
tetris_console   → minimal console runner (debug)
```

---

## Current State

| Part | Status |
|------|--------|
| `tetris_core`: board, collision, tetrominoes, game state, scoring, levels | done |
| Unit tests (Catch2) | done |
| Controller, console runner, networking, GUI | planned |

```
include/core/   public headers of the engine
src/core/       engine implementation (built as the tetris_core library)
tests/          unit tests and their own CMakeLists.txt
docs/           architecture notes
```

---

## Build

### Requirements
- A **C++17** compiler (MSVC / clang / gcc)
- **CMake ≥ 3.25** (needed for `CMakePresets.json`)
- **Git** and internet access on the first configure

Nothing else needs to be installed. Third-party libraries are downloaded and built by CMake itself with `FetchContent`, the first time you configure:

| Library | Used by |
|---------|---------|
| Catch2 | unit tests |
| SDL2, Dear ImGui | GUI (only when `BUILD_SDL_GUI` is ON) |

The downloads are cached in `build/<preset>/_deps`, so later builds work offline.

### Run the tests

```bash
cmake --preset tests          # configure (once, or after changing CMakeLists.txt)
cmake --build --preset tests  # compile
ctest --preset tests          # run the tests
```

### Build everything

The `all` preset builds every target that exists so far (today: `tetris_core` and the tests).

```bash
cmake --preset all
cmake --build --preset all
ctest --preset all
```

The `gui` preset (`cmake --preset gui`) builds the SDL2 + ImGui game once the GUI module is added. The first GUI build compiles SDL2 from source and takes a few minutes. On a machine with little RAM, limit parallel jobs, for example `cmake --build --preset all -j 4`.

### Clean

Everything under `build/` is generated and can be deleted safely.

```bash
cmake --build --preset tests --target clean   # remove compiled files, keep the configuration
cmake --build --preset tests --clean-first    # clean and rebuild in one step
rm -rf build                                  # full reset, including the CMake cache
```

Use `rm -rf build` when CMake reports a strange path or a stale setting, then configure again.

---

## Authors

* **Arthur Jorge**
* **Nicolas Lombardi**

---

## License

Educational use only (IN204 course project).
