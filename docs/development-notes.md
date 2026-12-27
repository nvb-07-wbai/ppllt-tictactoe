# Development Notes

## 1. Local Environment Setup (Windows / MSYS2 / SDL2)

The project targets **C++20** and supports two build modes via `CMakeLists.txt`:

- **Full GUI + Terminal build (`ENABLE_SDL=ON`, default):** Requires `CMake >= 3.16`, a C++20 compiler, `SDL2`, `SDL2_image`, `SDL2_ttf`, and `SDL2_mixer`.
  - On Windows with MSYS2 (`UCRT64`):
    ```bash
    pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
      mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_image \
      mingw-w64-ucrt-x86_64-SDL2_ttf mingw-w64-ucrt-x86_64-SDL2_mixer
    ```
  - Note: `CMakeLists.txt` conditionally guards `mingw32` (`if(MINGW)`) and `SDL2::SDL2main` (`if(WIN32 AND TARGET SDL2::SDL2main)`), and outputs executables directly to `${CMAKE_BINARY_DIR}` rather than the repository root.
- **Terminal-only build (`ENABLE_SDL=OFF`):** Requires only a C++20 compiler (no SDL2 libraries or media assets). Defines `DISABLE_SDL`, excludes `src/sdl/*.cpp`, and causes `-g` / `--gui_flag` to print an error to `stderr`, log `ERROR`, and exit with code `1`.

### Local Verification Environment Caveat
In the environment used to verify this publication copy, `g++` (MSYS2 UCRT64) and Python 3 were available, while **CMake and SDL2 packages were not installed**. Consequently:
- The **Terminal-only build**, unit tests, judge-mode tests, determinism checks, and CLI flags were compiled and verified with `g++ -std=c++20 -Wall -Wextra -O2 -DDISABLE_SDL` (0 warnings).
- The **`src/sdl/` frontend** was statically reviewed and patched surgically but was **not compiled, linked, or executed at runtime** in that environment.

## 2. Optional Media Asset Layout

Third-party and unclear-rights media assets from the original course demo (YouTube-sourced music, *Honor of Kings* voice lines, commercial localized fonts, and AI-edited derivative artwork) are excluded from this repository.

See [`../assets/README.md`](../assets/README.md) for the exact folder structure (`background/`, `end/`, `font/`, `nv_dao/`, `nv_phat/`, `sounds/`), expected filenames, `.wav` → `.mp3` audio fallback, and missing-asset fallback behavior. `CMakeLists.txt` only copies `assets/` beside the built executable when `ENABLE_SDL=ON` and `assets/background/` exists.

## 3. Refactoring & Bugfix Log (Publication Cleanup)

The following concrete defects and hygiene issues were resolved when preparing this clean repository copy:

| Area | Change | Files |
| :--- | :--- | :--- |
| **Terminal EvE prompt bug** | Decoded packed SDL `MUL_BOT_LEVEL_UI` contexts (`>= 100`) so Terminal EvE prints `Bot 1:` and `Bot 2:` instead of `Bot 102:` / `Bot 112:`. | `src/terminal/renderer.cpp` |
| **Deterministic RNG** | Replaced unseeded `std::random_device{}` generators across all three bots with the shared `generator` (`RANDOM_SEED = 8702`). | `src/game/bot/bot_lv{1,2,3}.cpp` |
| **EOF guard in judge mode** | Added `usesStdin` EOF/fail guards in `startGame()` / `playGame()` (and checked `getPlayerMove` return value), throwing `std::runtime_error` caught in `main.cpp` for clean exit (`rc=1`) instead of infinite looping on truncated inputs. | `src/game/engine.cpp`, `src/main.cpp` |
| **`BotLevel3` rule compliance** | Skipped `consecutive >= goal` scoring when `!immediateWin` (never awards `1000000` unless `Logic::checkWin` passes under active `EndRule`), aligned edge-blocking checks with `Logic::isEmptyHead`, and guarded the `goal > 3` branch. | `src/game/bot/bot_lv3.cpp` |
| **Factory safety** | Updated `BotFactory::createBot` invalid-level fallback to return `nullptr` (matching its docstring) and added a null-check in `Engine::playGame`. | `src/game/bot/bot_factory.cpp`, `src/game/engine.cpp` |
| **Logic deduplication** | Delegated `Logic::checkWin` to `Logic::getWinLine(...).has_value()`. | `src/game/logic.cpp` |
| **Headers, safety & hygiene** | Added missing `<vector>`, `<limits>`, and `<sstream>` headers; wrapped `std::stoi` calls in `SDLInteraction` inside `safeStoi` (`try/catch`); changed `inline static` to `inline` in `setup.h`; reset `cin_backup = nullptr` in `TerminalInteraction::closeInteraction`; removed unused constants, dead branches/switch cases, redundant includes, stale `TODO` comments, and verbose template docblocks; ensured trailing newlines across source files; fixed `"Ternimal"` / `"isSlected"` typos. | `src/game/*`, `src/terminal/*`, `src/sdl/*`, `src/utils/*` |
| **CMake & dual build** | Removed hardcoded root output directory and SDL3 comments; added `option(ENABLE_SDL ... ON)`, `if(MINGW)` / `if(WIN32 AND TARGET SDL2::SDL2main)` guards, and guarded `POST_BUILD` asset copying. | `CMakeLists.txt`, `src/main.cpp` |
| **Privacy & UI labels** | Changed `VERSION` to `"0.4.0"`, replaced hardcoded SDL version string with dynamic `VERSION`, updated maintainer handle to `WenBai (wbai)` (keeping starter credit `baluong.87`), and updated the Hard bot SDL label from `"Tìm kiếm sâu hơn"` to `"Đánh giá thế cờ nâng cao"` to match its 1-ply heuristic implementation. | `src/utils/config.h`, `src/utils/logger.cpp`, `src/sdl/renderer.cpp` |

### Remaining Non-Blocking Observations (`src/sdl/`)
- Hardcoded Windows font fallback paths (`C:/Windows/Fonts/...`) in `SDLRenderer`.
- Duplicated `assetPath()` helper in `src/sdl/audio.cpp` and `src/sdl/renderer.cpp`.
- Per-frame `TTF_RenderUTF8_Blended` surface/texture recreation (no text caching).
- `SDLRenderer::showResult` embeds an `SDL_PollEvent` loop and `SDLRenderer` prints brief status messages to `std::cout`.

## 4. Test Instructions

### Compile Terminal-Only Executable & Unit Tests (`g++`)
```powershell
mkdir -Force build
g++ -std=c++20 -Wall -Wextra -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 -DDISABLE_SDL `
  src/main.cpp src/game/engine.cpp src/game/logic.cpp `
  src/game/interface/i_renderer.cpp src/game/interface/i_interaction.cpp `
  src/game/bot/bot.cpp src/game/bot/bot_factory.cpp `
  src/game/bot/bot_lv1.cpp src/game/bot/bot_lv2.cpp src/game/bot/bot_lv3.cpp `
  src/terminal/renderer.cpp src/terminal/interaction.cpp `
  src/utils/config.cpp src/utils/logger.cpp -o build/game.exe

g++ -std=c++20 -Wall -Wextra -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 -DDISABLE_SDL `
  tests/test_core.cpp src/game/logic.cpp src/game/bot/bot.cpp src/game/bot/bot_factory.cpp `
  src/game/bot/bot_lv1.cpp src/game/bot/bot_lv2.cpp src/game/bot/bot_lv3.cpp `
  src/utils/config.cpp src/utils/logger.cpp -o build/test_core.exe
```

### Run Unit & Judge Tests
```powershell
.\build\test_core.exe
python tests/run_tests.py
```

- `build/test_core.exe` covers `Logic` (4 directions, `EndRule::NONE`/`OPEN_ONE`/`OPEN_TWO`, board edges), `BotFactory`, determinism under `RANDOM_SEED`, win/block selection, `BotLevel3` blocked full-line `EndRule` compliance, and `parseArgs`.
- `tests/run_tests.py` runs all 7 cases in `tests/judge_cases/` (including `07_truncated_eof.txt` with a timeout to verify prompt termination).
- **PowerShell 5.1 note:** PowerShell strips empty `""` arguments when calling native `.exe` binaries. To disable file logging (`-l` with no path), pass `-l` at the end of the command line or invoke from Python, `cmd.exe`, or bash.

## 5. Remaining Scope (Level 3 — Not Implemented)

The optional Level 3 (Functional Programming) assignment requirements are **not implemented** in this repository:
- Functional Core / Imperative Shell refactor (`src/core/`, `src/shell/`)
- Immutable `Board`/`GameState`, pure `applyTurn`, recursive/fold `playGame()`
- Functional combinators (`fp::pipe`, `fp::compose`, `fp::curry`) and closure-returning `makeBot`
- Dependency-injected `Logger` instance and explicit `Rng&` parameters
- CLI flags `-p`/`--parallel` and `-s` seed override
- Formal proofs, property-based tests, or parallel bot evaluation benchmarks
