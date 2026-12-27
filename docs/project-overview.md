# Project Overview

## 1. Problem Statement

Standard Tic-Tac-Toe is played on a fixed `3x3` grid with a win condition of `3` consecutive marks. As a software engineering exercise, this project generalizes the game into a configurable grid-based strategy game ("PPLLT Tic-Tac-Toe") supporting:

- Board dimensions `N x N` where `3 <= N <= 12`
- Configurable consecutive win length `goal` where `3 <= goal <= N`
- Configurable open-end victory rules (`EndRule::NONE`, `EndRule::OPEN_ONE`, `EndRule::OPEN_TWO`)
- Three play modes: Player vs Player (`PVP`), Player vs Bot (`PVE`), and Bot vs Bot (`EVE`)
- Three computer opponent tiers (`EASY`, `MEDIUM`, `HARD`)
- Dual frontends sharing one core engine: an interactive/judge **Terminal** interface and an **SDL2** graphical interface themed around Buddhist and Taoist ink-wash aesthetics

## 2. Academic Context and Methodology Progression

This repository is a cleaned, public portfolio copy of a university major assignment for **Programming Methodology (*Phương pháp luận lập trình*)**. The course structures the same generalized Tic-Tac-Toe problem across three progressive programming paradigms:

| Level | Paradigm | Architectural Goal | Status in This Repository |
| :--- | :--- | :--- | :--- |
| **Level 1** | Procedural Programming | Five-module functional decomposition (`Engine`, `Logic`, `Interaction`, `Renderer`, `Bot`), CLI parsing, logging, and automated judge mode (`<winner> <turns>`) | Complete (ported inside the Level 2 OOP architecture) |
| **Level 2** | Object-Oriented Programming & GUI | Multi-file OOP applying encapsulation, inheritance, abstraction, and polymorphism; `BotFactory` factory pattern; dual Terminal and SDL2 interfaces behind `I_Renderer` and `I_Interaction` | Complete (with known design limitations documented in [requirements-mapping.md](requirements-mapping.md)) |
| **Level 3** | Functional Programming *(bonus/optional)* | Functional Core / Imperative Shell (`src/core/`, `src/shell/`), immutable `GameState`, higher-order combinators (`pipe`, `compose`, `curry`), dependency-injected logger/RNG, formal proofs or parallel evaluation | **Not implemented** |

> **Scope note:** No standalone single-file procedural Level 1 submission (`game.cpp`) is stored here; all Level 1 capabilities live inside the modular Level 2 C++20 codebase. Zero Level 3 code is implemented in this repository.

## 3. Assignment Objectives

1. **Modularity and separation of concerns:** Keep board rules (`Logic`), turn orchestration (`Engine`), AI strategies (`Bot` hierarchy), UI presentation (`I_Renderer`), input handling (`I_Interaction`), and diagnostics (`Logger`) in distinct modules.
2. **Interface-driven dual frontend:** Run the same game loop in both a console environment (including non-interactive judge evaluation) and an SDL2 desktop window by swapping concrete renderer/interaction implementations in `src/main.cpp`.
3. **Deterministic automation and observability:** Support non-interactive test execution via `-j`/`--judge` and `-i`/`--input`, structured logging with severity levels (`DEBUG` through `MSG`), and execution-time measurement for bot moves via `measureExecutionTime` (`src/utils/helper.h`, delegating to `Logger::measureExecutionTime`).
4. **Defensive engineering:** Validate board dimensions, win goals, rules, modes, and moves across both interfaces, handle malformed/truncated judge input cleanly, and support Terminal-only builds (`-DENABLE_SDL=OFF`) when SDL2 libraries are unavailable.

## 4. High-Level Scope and Limitations

### Included in This Repository
- Complete C++20 source tree under `src/` (`game/`, `terminal/`, `sdl/`, `utils/`)
- CMake build configuration supporting both full SDL2 builds and Terminal-only builds (`-DENABLE_SDL=OFF`)
- Automated unit test runner (`tests/test_core.cpp`) and judge-mode test harness (`tests/run_tests.py`, `tests/judge_cases/`)
- Curated, metadata-free screenshots from original course demo runs under `docs/screenshots/`
- Expected optional media layout documentation in [`assets/README.md`](../assets/README.md)

### Explicitly Out of Scope or Excluded
- **Level 3 (Functional Programming):** Not implemented (`src/core/`, `src/shell/`, immutable state pipelines, `-p`/`-s` CLI flags, formal proofs, parallel bot evaluation).
- **Third-party media assets:** Audio tracks, voice lines, commercial fonts, and derived artwork used in the original course demo are excluded from this public repository due to third-party copyright/licensing constraints. See [`assets/README.md`](../assets/README.md) for the expected directory layout and graceful fallback behavior.
- **No fabricated open-source license:** Because this repository publishes academic coursework and documents excluded third-party asset expectations, no `LICENSE` file claiming MIT/Apache licensing is included.
- **Course grading harness and private archives:** Original instructor `grader.py`, raw session logs containing local environment paths, and course report PDFs are excluded.

## 5. Attribution

- **Repository maintainer:** `WenBai (wbai)`
- **Starter template acknowledgment:** Built upon the course starter architecture credited to `baluong.87`.
