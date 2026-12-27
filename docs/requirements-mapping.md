# Requirements Mapping (Traceability Matrix)

This document maps the authoritative **Level 1**, **Level 2**, and **Level 3** course assignment specifications for **Programming Methodology (*Phương pháp luận lập trình*)** to the actual implementation in this repository.

Status definitions:
- **Implemented:** Fully realized in code and aligned with the specification.
- **Partial:** Functionally present, with documented design limitations or environmental caveats.
- **Missing:** Not implemented in this repository.

---

## 1. Level 1 — Procedural Programming Requirements

> In this repository, all Level 1 procedural requirements are implemented within the refactored Level 2 OOP structure rather than a standalone single-file `game.cpp`.

| Requirement | Status | Evidence (File & Symbol) | Notes |
| :--- | :--- | :--- | :--- |
| Generalized board `12x12`, `3 <= size <= 12`, `3 <= goal <= size`, cell symbols `'-'`, `'X'`, `'O'`, 0-based coordinates | Implemented | `src/game/setup.h` (`BOARD_N_MIN`, `BOARD_N_MAX`, `GameSetup`); `src/game/logic.cpp` (`initBoard`); `src/terminal/interaction.cpp` (`selectSize`, `selectGoal`) | Enforced in both Terminal and SDL2 interactions. |
| Core game logic (`initBoard`, `isValidMove`, `makeMove`, 4-direction `checkWin` with `EndRule`, `checkDraw`) | Implemented | `src/game/logic.cpp` (`initBoard`, `isValidMove`, `makeMove`, `isEmptyHead`, `checkWin`, `checkDraw`, `getWinLine`) | `checkWin` delegates to `getWinLine(...).has_value()`. Default `EndRule::OPEN_TWO`. Per specification, `isEmptyHead` treats board boundaries and same symbols as open. |
| Game modes (`PVP`, `PVE`, `EVE`) and lifecycle (`startGame`, `playGame`, `endGame`) | Implemented | `src/game/setup.h` (`GameMode`); `src/game/engine.cpp` (`startGame`, `playGame`, `endGame`) | Orchestrated by `Engine`. |
| Input validation, 0-based `getPlayerMove`, and `std::cin` redirection for judge input | Implemented | `src/terminal/interaction.cpp` (`validateInput`, `getInput`, `initInteraction`, `closeInteraction`, `getPlayerMove`); `src/game/engine.cpp` | EOF guard added during repository cleanup so truncated judge input files terminate cleanly instead of hanging. |
| Bot module: `EASY` (`random_pick`), `MEDIUM` (`simple_heuristic`), `HARD` (`hard_level`) | Implemented | `src/game/bot/bot_lv1.cpp`, `src/game/bot/bot_lv2.cpp`, `src/game/bot/bot_lv3.cpp` | All three bots restored to shared seeded `generator` (`RANDOM_SEED = 8702`) during cleanup for reproducible games. `BotLevel3` honors `EndRule` on full-length lines and aligns edge-blocking checks with `Logic::isEmptyHead`. |
| Structured logging (`DEBUG`–`MSG`) and execution timing helper | Implemented | `src/utils/logger.{h,cpp}`; `src/utils/helper.{h,tpp}`; `src/game/engine.cpp` | Used to record bot move execution durations at `DEBUG` level. |
| Judge mode (`-j`/`--judge`, `-i`/`--input`, exact `<winner> <turns>` output) | Implemented | `src/utils/config.cpp` (`parseArgs`); `src/game/engine.cpp`; `src/terminal/renderer.cpp` (`printResult`) | Prints `<winner> <turns>\n` where `winner` is `0`, `1`, or `-1` (draw). |

---

## 2. Level 2 — Object-Oriented Programming & SDL2 GUI Requirements

| Requirement | Status | Evidence (File & Symbol) | Notes |
| :--- | :--- | :--- | :--- |
| All 4 OOP pillars (Encapsulation, Inheritance, Abstraction, Polymorphism) | Implemented | `I_Renderer`, `I_Interaction`, `Bot` (abstract); `Terminal*`, `SDL*`, `BotLevel1..3` (inheritance + polymorphism); `Engine` private state; `src/main.cpp` | Verified active at runtime via polymorphic dispatch through base pointers/references. |
| Factory design pattern (`BotFactory`) | Implemented | `src/game/bot/bot_factory.{h,cpp}` (`BotFactory::createBot`) | Cleanup updated default branch to return `nullptr` for invalid levels (matching its docstring) with null-check in `Engine`. |
| Dual-interface balance and SOLID compliance (`Engine` agnostic to UI backend) | Partial | `src/game/engine.cpp`; `src/terminal/interaction.cpp`; `src/sdl/renderer.cpp` | **Remaining design limitation:** `Engine` still checks `config->gui_flag` in several places (e.g., menu order, title settings flow, idle callbacks). `I_Interaction` includes GUI-specific methods (`selectTitleAction`, `selectSettings`) stubbed as no-ops in `TerminalInteraction` (ISP trade-off). `SDLRenderer::showResult` runs its own `SDL_PollEvent` loop (SRP trade-off) and emits console status lines. |
| Terminal frontend (`TerminalRenderer`, `TerminalInteraction`) | Implemented | `src/terminal/renderer.{h,cpp}`, `src/terminal/interaction.{h,cpp}` | Supports ANSI-colored ASCII board, side status panel, and judge output. **Cleanup fix:** resolved the EvE prompt bug that previously printed `Bot 102:` / `Bot 112:` instead of `Bot 1:` / `Bot 2:`. |
| SDL2 GUI frontend (`SDLRenderer`, `SDLInteraction`, `SDLAudio`) | Partial | `src/sdl/{renderer,interaction,audio}.{h,cpp}` | Implemented with SDL2, `SDL2_image`, `SDL2_ttf`, and `SDL2_mixer` (menus, Vietnamese typography, board preview, animations, audio mixing). **Caveat:** media assets are excluded from the public repo (see [`../assets/README.md`](../assets/README.md)) and SDL2 linking/runtime execution was not verified in the local test environment where SDL2 is absent. |
| CLI flags (`-j`, `-i`, `-g`/`--gui_flag`, `-v`, `-l [path]`, `-h`) | Implemented | `src/utils/config.cpp` (`parseArgs`, `configHelpStr`) | Empty `-l` disables file logging and logs to console. Passing `-g` on a `-DENABLE_SDL=OFF` build reports that SDL2 support is disabled and exits cleanly. |
| Cross-platform CMake build (`CMakeLists.txt`, C++20, `assets/` handling) | Partial | `CMakeLists.txt` | **Cleanup fix:** removed hardcoded `CMAKE_RUNTIME_OUTPUT_DIRECTORY` (now builds into `${CMAKE_BINARY_DIR}`), guarded `mingw32`/`SDL2::SDL2main`, guarded `POST_BUILD` asset copy with `EXISTS "${CMAKE_SOURCE_DIR}/assets/background"`, and added `option(ENABLE_SDL ... ON)`. Full CMake + SDL2 configure/build was not run in the local environment due to missing CMake/SDL2 packages. |
| Course demo visuals (`docs/screenshots/`) | Implemented | `docs/screenshots/` | Curated subset of metadata-free screenshots from original course demo runs, excluding screenshots containing student IDs or local paths. Raw `logs/` containing local paths are excluded. |

---

## 3. Level 3 — Functional Programming Requirements (Bonus / Optional)

| Requirement | Status | Evidence | Notes |
| :--- | :--- | :--- | :--- |
| Functional Core / Imperative Shell directory split (`src/core/`, `src/shell/`) | Missing | Absent from `src/` | Repository strictly preserves the Level 2 layout (`game/`, `terminal/`, `sdl/`, `utils/`). |
| Tier 1 Task 1: Pure `core::logic`, immutable `applyMove`, `filter->map->reduce` pipeline, recursion | Missing | `src/game/logic.cpp` uses mutating `makeMove` and imperative loops | No immutable `Board`/`GameState` value types or `std::ranges` pipelines. |
| Tier 1 Task 2: Pure `bot_pure` HOF (`makeBot` returning closures, explicit `Rng&` parameter) | Missing | `src/game/bot/*` uses OOP virtual classes and shared `generator` | No `BotFn` type or injected `Rng&`. |
| Tier 1 Task 3: Instance-based `Logger` injected into `Engine` and `LogSink` HOF | Missing | `src/utils/logger.{h,cpp}` uses namespace-level static state | Not refactored to dependency-injected logger instances. |
| Tier 2: Immutable `GameState`, `applyTurn`, fold/tail-recursive `playGame()`, `fp::pipe`/`compose`/`curry` | Missing | `src/game/engine.cpp` runs an imperative loop mutating `gameSetup.board` | No `pipeline.h` or FP combinators. |
| Tier 3 (Branch A: formal proofs + property tests; OR Branch B: parallel bot evaluation, `-p`/`-s` flags, benchmarks) | Missing | Absent from `src/`, `tests/`, `CMakeLists.txt` | No `-p`/`--parallel`, `-s` seed flag, proofs, or parallel benchmarks. |

---

## 4. Summary of Resolution vs. Remaining Limitations

### Resolved During Repository Cleanup
- Fixed Terminal EvE bot index display (`Bot 102`/`Bot 112` → `Bot 1`/`Bot 2`).
- Restored deterministic seeded RNG (`RANDOM_SEED = 8702`) across `BotLevel1`, `BotLevel2`, and `BotLevel3`.
- Added EOF guards in `Engine` and `TerminalInteraction` to prevent infinite loops on truncated judge input files.
- Fixed `BotLevel3` full-line `EndRule` handling (skips `consecutive >= goal` when `!immediateWin`), guarded `goal > 3` branch, and aligned edge-blocking checks with `Logic::isEmptyHead`.
- Fixed `BotFactory::createBot` fallback to return `nullptr` and checked for `nullptr` in `Engine`.
- Deduplicated `Logic::checkWin` to call `Logic::getWinLine(...).has_value()`.
- Fixed missing standard headers, unused includes, dead code, stale `TODO` comments, `std::stoi` exception guards in `SDLInteraction`, and `CMakeLists.txt` output/portability bugs.
- Added `-DENABLE_SDL=OFF` Terminal-only build support and automated C++20/Python tests (`tests/`).
- Sanitized version string (`0.4.0`), attribution (`WenBai (wbai)`), and screenshots to remove student IDs and local paths.

### Remaining Design Limitations
- `Engine` retains `config->gui_flag` branching across multiple sites instead of delegating all UI flow differences strictly behind interfaces.
- `I_Interaction` includes GUI-oriented methods (`selectTitleAction`, `selectSettings`) that are no-ops in `TerminalInteraction`.
- `SDLRenderer::showResult` contains an internal `SDL_PollEvent` loop and prints ANSI status lines to `std::cout`.
- `Logger` uses static/namespace state rather than instance injection (which would only be required by Level 3).
- Level 3 (Functional Programming) is **0% implemented**.
