# PPLLT Tic-Tac-Toe

Generalized `N x N` Tic-Tac-Toe implemented in **C++20** with a dual **Terminal** and **SDL2** GUI architecture, configurable victory rules, and three heuristic AI bot tiers.

This repository is a cleaned public portfolio copy of a university major assignment for **Programming Methodology (*Phương pháp luận lập trình*)**.

---

## Assignment Scope

| Level | Paradigm | Description | Status |
| :--- | :--- | :--- | :--- |
| **Level 1** | Procedural Programming | Generalized `N x N` board, `EndRule`, PvP/PvE/EvE, 3 bot tiers, CLI parsing, logging, judge mode (`<winner> <turns>`) | Complete *(integrated into the Level 2 OOP codebase)* |
| **Level 2** | OOP & SDL2 GUI | 4 OOP pillars, `BotFactory`, dual `I_Renderer` / `I_Interaction` frontends (Terminal & SDL2), CMake build | Complete *(see [Limitations](#limitations))* |
| **Level 3** | Functional Programming *(bonus)* | Functional Core / Imperative Shell (`src/core/`, `src/shell/`), immutable state pipelines, parallel evaluation / formal proofs | **Not implemented** |

See [docs/project-overview.md](docs/project-overview.md) and [docs/requirements-mapping.md](docs/requirements-mapping.md) for the full requirement traceability matrix.

---

## Features

- **Generalized Board & Rules:** Play on any board size `3 <= N <= 12` with configurable win goal `3 <= goal <= N` and open-end victory rules (`EndRule::NONE`, `EndRule::OPEN_ONE`, `EndRule::OPEN_TWO`, defaulting to `OPEN_TWO`).
- **Play Modes:** `PVP` (Player vs Player), `PVE` (Player vs Bot), and `EVE` (Bot vs Bot).
- **3-Tier AI Bots** (using shared seeded `std::mt19937 generator(8702)` for reproducibility):
  - `EASY` (`BotLevel1`): uniform random selection over empty cells.
  - `MEDIUM` (`BotLevel2`): immediate win/block checks plus adjacency, center distance, and light noise heuristic.
  - `HARD` (`BotLevel3`): 1-ply pattern-evaluation heuristic honoring `EndRule` and open-three/open-four forks (not deep minimax/tree search).
- **Dual Frontend:**
  - **Terminal UI:** ANSI-colored ASCII board, side metadata panel, and non-interactive judge output (`<winner> <turns>`).
  - **SDL2 GUI:** Ink-wash Buddhist vs. Taoist themed interface with Vietnamese typography, menus, board preview, animations, and optional audio mixing (`SDL_mixer`).
- **Logging & Diagnostics:** Timestamped console/file logger (`DEBUG`, `INFO`, `WARNING`, `ERROR`, `MSG`) and bot move execution timing via `measureExecutionTime` (`src/utils/helper.h`, delegating to `Logger::measureExecutionTime`).
- **Judge Mode:** Automated non-interactive evaluation via `-j` / `--judge` and `-i` / `--input`, with EOF guards for truncated input files.

---

## Technologies

- **Language:** C++20
- **Build System:** CMake (`>= 3.16`), with optional `-DENABLE_SDL=OFF` Terminal-only builds (also directly compilable with `g++`)
- **GUI / Media (optional, `ENABLE_SDL=ON`):** SDL2, `SDL2_image`, `SDL2_ttf`, `SDL2_mixer`
- **Testing:** Lightweight C++20 unit test runner + Python 3 judge-mode runner

---

## Architecture

`src/main.cpp` parses CLI flags into `RunConfig`, initializes `Logger`, selects either the **Terminal** or **SDL2** concrete pair implementing `I_Renderer` and `I_Interaction`, and injects them into `Engine`.

```mermaid
%% Flowchart: High-level runtime architecture
flowchart TD
    cli["CLI Args (-j, -i, -g, -v, -l, -h)"] --> mainFn["main() -> RunConfig + Logger"]
    mainFn --> pick{"!gui_flag || judge_mode<br/>(or DISABLE_SDL)"}
    mainFn --> engine["Engine (src/game/engine.cpp)"]

    subgraph gameCore ["Core Game (src/game/)"]
        engine --> logic["Logic (initBoard, makeMove,<br/>getWinLine, checkWin, checkDraw)"]
        engine --> factory["BotFactory::createBot()"]
        factory --> bots["Bot -> BotLevel1 -> BotLevel2 -> BotLevel3"]
    end

    engine --> iRen["I_Renderer"]
    engine --> iInt["I_Interaction"]

    pick -- "Terminal" --> term["TerminalRenderer & TerminalInteraction"]
    pick -- "SDL2 (ENABLE_SDL=ON)" --> sdl["SDLRenderer, SDLInteraction & SDLAudio"]

    term -. "implements" .-> iRen
    term -. "implements" .-> iInt
    sdl -. "implements" .-> iRen
    sdl -. "implements" .-> iInt

    classDef entry fill:#e0f2fe,stroke:#0284c7,color:#0c4a6e
    classDef dec fill:#ffedd5,stroke:#ea580c,color:#7c2d12
    classDef core fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef iface fill:#fef3c7,stroke:#d97706,color:#78350f
    classDef termC fill:#dcfce7,stroke:#16a34a,color:#14532d
    classDef sdlC fill:#ede9fe,stroke:#7c3aed,color:#3b0764

    class cli,mainFn entry
    class pick dec
    class engine,logic,factory,bots core
    class iRen,iInt iface
    class term termC
    class sdl sdlC
```

Detailed class hierarchy, bot algorithm descriptions, sequence diagram, and OOP/SOLID notes are in [docs/architecture.md](docs/architecture.md).

---

## Project Structure

```text
ppllt-tictactoe/
├── .gitignore
├── CMakeLists.txt
├── README.md
├── assets/
│   └── README.md               # Optional third-party media layout & fallback rules
├── docs/
│   ├── architecture.md         # Module design, OOP pillars, bot algorithms, diagrams
│   ├── development-notes.md    # Setup, bugfix log, testing notes, Level 3 scope
│   ├── project-overview.md     # Problem statement, academic context, scope
│   ├── requirements-mapping.md # Level 1–3 traceability matrix
│   └── screenshots/            # Vetted, metadata-free course demo screenshots
├── src/
│   ├── main.cpp
│   ├── game/
│   │   ├── engine.{h,cpp}
│   │   ├── logic.{h,cpp}
│   │   ├── setup.h
│   │   ├── bot/
│   │   │   ├── bot.{h,cpp}
│   │   │   ├── bot_factory.{h,cpp}
│   │   │   └── bot_lv{1,2,3}.{h,cpp}
│   │   └── interface/
│   │       ├── i_interaction.{h,cpp}
│   │       └── i_renderer.{h,cpp}
│   ├── sdl/
│   │   ├── audio.{h,cpp}
│   │   ├── interaction.{h,cpp}
│   │   └── renderer.{h,cpp}
│   ├── terminal/
│   │   ├── interaction.{h,cpp}
│   │   └── renderer.{h,cpp}
│   └── utils/
│       ├── config.{h,cpp}
│       ├── helper.{h,tpp}
│       └── logger.{h,cpp}
└── tests/
    ├── run_tests.py
    ├── test_core.cpp
    └── judge_cases/
        ├── 01_pvp_x_win.txt
        ├── 02_pvp_o_win.txt
        ├── 03_pvp_draw.txt
        ├── 04_pve_5x5.txt
        ├── 05_eve_med_vs_hard.txt
        ├── 06_eve_11x11.txt
        └── 07_truncated_eof.txt
```

---

## Screenshots

Selected screenshots below are preserved from the original course demo runs (with metadata verified empty and no student IDs or local paths). Third-party media assets used to render the original SDL2 screenshots are excluded from this repository; see [assets/README.md](assets/README.md).

> **Cultural motif note:** The Buddhist imagery in the SDL2 screenshots includes the traditional Buddhist *manji* (卍) symbol inside the halo, matching the game's Buddhist vs. Taoist theme.

| SDL2 Mode Selection Menu | SDL2 Active Gameplay (Board & Sprites) |
| :---: | :---: |
| ![SDL2 Mode Selection Menu](docs/screenshots/sdl_menu_mode.png) | ![SDL2 Active Gameplay](docs/screenshots/sdl_bot_move.png) |

| SDL2 Victory Screen (Đạo Giáo / X) | SDL2 Draw Screen |
| :---: | :---: |
| ![SDL2 Victory Screen](docs/screenshots/sdl_X_win.png) | ![SDL2 Draw Screen](docs/screenshots/sdl_draw.png) |

| Terminal `12x12` Draw Board |
| :---: |
| <img src="docs/screenshots/terminal_draw.png" alt="Terminal 12x12 Draw Board" width="420" /> |

---

## Installation & Execution

### Option 1: CMake — Full SDL2 GUI + Terminal Build (default)

**Prerequisites:** CMake `>= 3.16`, a C++20 compiler, `SDL2`, `SDL2_image`, `SDL2_ttf`, and `SDL2_mixer` (e.g., via MSYS2 `UCRT64` on Windows; see [docs/development-notes.md](docs/development-notes.md)).

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

The executable is written to `build/game.exe` (or `build/game` on Unix-like systems). To display artwork, fonts, and audio in GUI mode, place compatible local files according to [assets/README.md](assets/README.md); otherwise the renderer falls back to solid colors/shapes and skips missing audio.

### Option 2: CMake — Terminal-Only Build (`ENABLE_SDL=OFF`)

```bash
mkdir build && cd build
cmake -DENABLE_SDL=OFF ..
cmake --build .
```

### Option 3: Direct `g++` — Terminal-Only Build (no CMake / SDL2 required)

```powershell
mkdir -Force build
g++ -std=c++20 -Wall -Wextra -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 -DDISABLE_SDL `
  src/main.cpp src/game/engine.cpp src/game/logic.cpp `
  src/game/interface/i_renderer.cpp src/game/interface/i_interaction.cpp `
  src/game/bot/bot.cpp src/game/bot/bot_factory.cpp `
  src/game/bot/bot_lv1.cpp src/game/bot/bot_lv2.cpp src/game/bot/bot_lv3.cpp `
  src/terminal/renderer.cpp src/terminal/interaction.cpp `
  src/utils/config.cpp src/utils/logger.cpp -o build/game.exe
```

### CLI Flags

| Flag | Description |
| :--- | :--- |
| `-h`, `--help` | Print usage help and exit |
| `-g`, `--gui_flag` | Launch SDL2 GUI mode *(in `-DENABLE_SDL=OFF` builds, prints an error to `stderr` and exits with code `1`)* |
| `-j`, `--judge` | Enable non-interactive judge mode (outputs `<winner> <turns>`) |
| `-i`, `--input <file>` | Input file path for judge mode |
| `-v`, `--verbose` | Set logger minimum level to `DEBUG` |
| `-l`, `--log [path]` | Log file path (default: `log.txt` beside the executable; omitting the path disables file logging) |

> **PowerShell 5.1 note:** PowerShell strips empty `""` arguments when launching native `.exe` binaries. To disable file logging from PowerShell, place `-l` at the end of the command line (or invoke from Python, `cmd.exe`, or bash).

---

## Usage Examples

```powershell
# Interactive Terminal game (default)
.\build\game.exe

# SDL2 GUI mode (requires ENABLE_SDL=ON build)
.\build\game.exe -g

# Print CLI help
.\build\game.exe -h

# Verbose logging to a custom file
.\build\game.exe -j -v -l debug.log -i tests/judge_cases/05_eve_med_vs_hard.txt

# Judge mode (non-interactive, stdout: "<winner> <turns>")
.\build\game.exe -j -i tests/judge_cases/01_pvp_x_win.txt -l
```

Sample judge-mode outputs (`winner`: `0` = Player 1 / `X`, `1` = Player 2 / `O`, `-1` = Draw):

```text
0 5     # tests/judge_cases/01_pvp_x_win.txt
1 6     # tests/judge_cases/02_pvp_o_win.txt
-1 9    # tests/judge_cases/03_pvp_draw.txt
0 7     # tests/judge_cases/05_eve_med_vs_hard.txt
```

---

## Testing

Compile and run the C++20 unit tests and Python judge-mode suite (Terminal-only build):

```powershell
g++ -std=c++20 -Wall -Wextra -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 -DDISABLE_SDL `
  tests/test_core.cpp src/game/logic.cpp src/game/bot/bot.cpp src/game/bot/bot_factory.cpp `
  src/game/bot/bot_lv1.cpp src/game/bot/bot_lv2.cpp src/game/bot/bot_lv3.cpp `
  src/utils/config.cpp src/utils/logger.cpp -o build/test_core.exe

.\build\test_core.exe
python tests/run_tests.py
```

Verified results on the Terminal-only build (`g++ -std=c++20 -Wall -Wextra -O2 -DDISABLE_SDL`):

- **Compiler warnings:** `0` (`build/game.exe` and `build/test_core.exe`)
- **Unit tests (`build/test_core.exe`):** `48 passed, 0 failed` (`Logic`, 4 directions, `EndRule` + board edges, `BotFactory`, determinism, win/block checks, `BotLevel3` blocked full-line regression, `parseArgs`)
- **Judge tests (`python tests/run_tests.py`):** `7 passed, 0 failed` (including `07_truncated_eof.txt` terminating cleanly with `rc=1` and empty stdout)
- **Determinism check:** Repeated `05_eve_med_vs_hard.txt` runs both produced `0 7`
- **Terminal EvE prompt check:** Displays `Bot 1:` and `Bot 2:` (fixing an earlier `Bot 102:` / `Bot 112:` bug)
- **CLI checks:** `-h` (`rc=0`), `-g` on `DISABLE_SDL` build (`rc=1`, explicit error on `stderr`), `-v -l <file>` (`rc=0`, `DEBUG` log header `Version: 0.4.0 by WenBai (wbai)`)

> **Not executed locally:** CMake configure/build and SDL2 GUI runtime execution were **not** verified in this local environment because CMake and SDL2 packages were not installed.

---

## Limitations

- **Level 3 not implemented:** Functional Programming refactor (`src/core/`, `src/shell/`, immutable state pipelines, parallel evaluation, proofs) is 0% implemented.
- **Third-party media excluded:** Original audio, voice lines, commercial fonts, and derivative artwork are omitted from the repository; see [assets/README.md](assets/README.md).
- **`Engine` coupling:** `Engine` still inspects `config->gui_flag` in several places (e.g., menu ordering and idle callbacks), and `I_Interaction` includes GUI-specific methods stubbed as no-ops in `TerminalInteraction`.
- **SDL2 runtime not verified locally:** `src/sdl/` was statically reviewed and patched surgically, but compiling/running SDL2 requires an environment with SDL2 development libraries installed.

---

## Academic Context & Attribution

- **Course:** Programming Methodology (*Phương pháp luận lập trình*) — university major assignment (Level 1–2 completed; Level 3 bonus not implemented).
- **Repository maintainer:** `WenBai (wbai)`
- **Starter template acknowledgment:** Built upon the course starter template credited to `baluong.87` (preserved in `src/main.cpp` and `src/utils/config.cpp`).
- **Licensing note:** No `LICENSE` file is included; third-party media assets from the original course demo are excluded as documented in [assets/README.md](assets/README.md).

---

## Tóm tắt (Tiếng Việt)

**PPLLT Tic-Tac-Toe** là bài tập lớn môn **Phương pháp luận lập trình** được viết bằng **C++20**, mở rộng trò chơi Tic-Tac-Toe trên bàn cờ `N x N` (`3 <= N <= 12`) với số quân thắng tùy chỉnh (`3 <= goal <= N`), luật đầu mở (`EndRule::NONE`, `OPEN_ONE`, `OPEN_TWO`), ba chế độ chơi (`PVP`, `PVE`, `EVE`) và ba cấp độ bot (`EASY`, `MEDIUM`, `HARD` dùng heuristic 1 bước đánh giá thế cờ, **không** dùng minimax sâu).

- **Phạm vi hoàn thành:** Hoàn thành **Level 1** (tích hợp trong kiến trúc OOP) và **Level 2** (4 trụ cột OOP, `BotFactory`, hai giao diện Terminal và SDL2 qua `I_Renderer`/`I_Interaction`). **Level 3** (lập trình hàm) **chưa triển khai**.
- **Tài nguyên media:** Nhạc nền, giọng lồng tiếng, font thương mại và hình ảnh phái sinh của bản demo gốc không được đưa vào repository công khai (xem [assets/README.md](assets/README.md)). Một số ảnh chụp màn hình sạch, đã kiểm tra không chứa thông tin cá nhân hay metadata, được lưu tại `docs/screenshots/`.
- **Biên dịch & kiểm thử:** Hỗ trợ build đầy đủ SDL2 qua CMake (`ENABLE_SDL=ON`) và build Terminal-only (`-DENABLE_SDL=OFF` hoặc biên dịch trực tiếp bằng `g++`). Trên môi trường cục bộ không cài sẵn CMake/SDL2, bản Terminal-only đã biên dịch với **0 cảnh báo**, vượt qua **48/48** unit test (`build/test_core.exe`) và **7/7** test judge (`tests/run_tests.py`); bản SDL2 GUI chỉ được rà soát tĩnh và chưa chạy thực tế trong môi trường kiểm thử này.
- **Hạn chế còn lại:** Level 3 chưa thực hiện; `Engine` vẫn còn nhánh kiểm tra `config->gui_flag` và `I_Interaction` vẫn chứa một số phương thức riêng cho GUI để trống bên Terminal.
- **Ghi nhận:** Duy trì bởi `WenBai (wbai)`, dựa trên mã khung môn học của `baluong.87`. Repository không đính kèm file `LICENSE`.
