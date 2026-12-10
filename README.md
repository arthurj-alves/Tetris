# Multiplayer Tetris – IN204 Project

A **Tetris** implementation written in **C++17**, developed for the **IN204 Object-Oriented Programming** course.

> Status: project bootstrap. The repository currently contains only the build configuration and the planned architecture. Code is added module by module.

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

## Build

### Requirements
- A **C++17** compiler (MSVC / clang / gcc)
- **CMake ≥ 3.16**
- **vcpkg** for third-party libraries (see `vcpkg.json`)

The project detects vcpkg from `VCPKG_ROOT`, then `$HOME/vcpkg`, then `./vcpkg`.

```bash
cmake -S . -B build
cmake --build build
```

---

## Authors

* **Arthur Jorge**
* **Nicolas Lombardi**

---

## License

Educational use only (IN204 course project).
