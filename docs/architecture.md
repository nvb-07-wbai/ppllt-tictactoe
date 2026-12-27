# Architecture

## 1. System Overview

The project uses a **Level 2 Object-Oriented Architecture** with a dual-frontend design. `src/main.cpp` serves as the composition root: it parses CLI flags (`RunConfig`), initializes `Logger`, selects either the **Terminal** or **SDL2** concrete pair implementing `I_Renderer` and `I_Interaction`, and injects them into `Engine`.

```mermaid
%% Flowchart: Runtime architecture and frontend selection pipeline
flowchart TD
    cli["CLI Args (-j, -i, -g, -v, -l, -h)"] --> parse["parseArgs() -> RunConfig<br/>(src/utils/config.cpp)"]
    parse --> mainRoot["main()<br/>Composition Root"]
    mainRoot --> loggerInit["Logger::init()<br/>(src/utils/logger.cpp)"]
    mainRoot --> uiSelect{"!gui_flag || judge_mode<br/>(or DISABLE_SDL)"}

    subgraph core ["Core Game Layer (src/game/)"]
        engine["Engine<br/>(init, startGame, playGame, endGame, close)"]
        logic["Logic namespace<br/>(initBoard, isValidMove, makeMove,<br/>checkWin, checkDraw, getWinLine)"]
        botFactory["BotFactory::createBot()"]
        bots["Bot Hierarchy<br/>(Bot -> BotLevel1 -> BotLevel2 -> BotLevel3)"]
        engine --> logic
        engine --> botFactory
        botFactory --> bots
    end

    subgraph iface ["Abstract Interfaces (src/game/interface/)"]
        iRenderer["I_Renderer"]
        iInteraction["I_Interaction"]
    end

    subgraph term ["Terminal Backend (src/terminal/)"]
        termR["TerminalRenderer<br/>(ANSI board, judge output)"]
        termI["TerminalInteraction<br/>(stdin / file redirect)"]
    end

    subgraph sdl ["SDL2 Backend (src/sdl/)"]
        sdlR["SDLRenderer<br/>(SDL2, image, ttf, animations)"]
        sdlI["SDLInteraction<br/>(event loops, mouse/keys)"]
        sdlA["SDLAudio<br/>(SDL_mixer, optional assets)"]
        sdlR --> sdlA
        sdlI --> sdlA
    end

    mainRoot --> engine
    uiSelect -- "Yes" --> term
    uiSelect -- "No (ENABLE_SDL=ON)" --> sdl
    engine --> iRenderer
    engine --> iInteraction
    termR -. "implements" .-> iRenderer
    termI -. "implements" .-> iInteraction
    sdlR -. "implements" .-> iRenderer
    sdlI -. "implements" .-> iInteraction

    classDef trigger fill:#e0f2fe,stroke:#0284c7,color:#0c4a6e
    classDef coreNode fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef ifaceNode fill:#fef3c7,stroke:#d97706,color:#78350f
    classDef termNode fill:#dcfce7,stroke:#16a34a,color:#14532d
    classDef sdlNode fill:#ede9fe,stroke:#7c3aed,color:#3b0764
    classDef decision fill:#ffedd5,stroke:#ea580c,color:#7c2d12

    class cli,parse,mainRoot,loggerInit trigger
    class uiSelect decision
    class engine,logic,botFactory,bots coreNode
    class iRenderer,iInteraction ifaceNode
    class termR,termI termNode
    class sdlR,sdlI,sdlA sdlNode
```

> **Note:** In Terminal-only builds (`-DENABLE_SDL=OFF` / `-DDISABLE_SDL`), `src/sdl/*.cpp` are excluded at compile time; passing `-g` prints an informational error message and exits cleanly instead of launching SDL2.

---

## 2. Module Responsibilities

| Directory / File | Responsibility |
| :--- | :--- |
| `src/main.cpp` | Entry point: parses `RunConfig`, initializes `Logger`, chooses concrete `I_Renderer` and `I_Interaction`, runs `Engine` lifecycle, catches `QuitException` and `NotImplementedException`, frees resources. |
| `src/game/setup.h` | Shared constants (`BOARD_N_MIN = 3`, `BOARD_N_MAX = 12`, `RANDOM_SEED = 8702`), enums (`BotLevel`, `GameMode`, `SelectType`, `TitleAction`, `EndRule`), `GameSetup`, `GameResult`, exceptions, and the shared `std::mt19937 generator(RANDOM_SEED)`. |
| `src/game/logic.{h,cpp}` | Stateless board operations under `namespace Logic`: initialization, bounds/occupancy checks, placement, open-end check (`isEmptyHead`), win-line scanning (`getWinLine`), win check (`checkWin` delegating to `getWinLine`), and full-board draw detection (`checkDraw`). |
| `src/game/engine.{h,cpp}` | Lifecycle controller managing setup prompts, turn loop, bot timing instrumentation, win/draw transitions, and judge-mode delegation. |
| `src/game/interface/i_renderer.{h,cpp}` | Abstract rendering contract (`init`, `clearScreen`, menu feedback, `displayBoard`, `showMove`, `showPlayer`, `showTurnAnimationFrame`, `showResult`, `printResult`, `close`). |
| `src/game/interface/i_interaction.{h,cpp}` | Abstract input contract (`init`, `pause`, `selectTitleAction`, `selectSettings`, `selectSize`, `selectGoal`, `selectEndRule`, `selectGameMode`, `selectBotLevel`, `getPlayerMove`, `close`). |
| `src/game/bot/` | Abstract `Bot` base class, three concrete bot tiers (`BotLevel1`, `BotLevel2`, `BotLevel3`), and `BotFactory`. |
| `src/terminal/` | `TerminalRenderer` (ANSI-colored ASCII grid, side metadata panel, judge output `<winner> <turns>`) and `TerminalInteraction` (validated console parsing + `std::cin` file redirection for judge mode). |
| `src/sdl/` | `SDLRenderer` (window/texture/font rendering, character/halo visuals, animations), `SDLInteraction` (SDL event loops for menus and grid selection), and `SDLAudio` (`SDL_mixer` wrapper with `.mp3` fallback if `.wav` assets are absent). |
| `src/utils/config.{h,cpp}` | CLI argument parser (`parseArgs`), `RunConfig`, help text (`configHelpStr`), `VERSION` constant (`"0.4.0"`). |
| `src/utils/logger.{h,cpp}` | File and console logger with timestamped severity levels (`DEBUG`, `INFO`, `WARNING`, `ERROR`, `MSG`), ANSI coloring, and `Logger::measureExecutionTime`. |
| `src/utils/helper.{h,tpp}` | Thin `measureExecutionTime` template wrapper delegating to `Logger::measureExecutionTime`. |

---

## 3. Four Pillars of Object-Oriented Programming

```mermaid
%% Class Diagram: OOP hierarchy for bots and dual-interface frontends
classDiagram
    class I_Renderer {
        <<interface>>
        +init(config) void*
        +clearScreen() void*
        +showSelectMenu(type, context) void*
        +displayBoard(board, size) void*
        +showMove(row, col, player, is_bot, level) void*
        +showResult(winner, is_bot, winLine) void*
        +printResult(gameResult) void*
        +close() void*
    }
    class TerminalRenderer {
        +init(config) void
        +displayBoard(board, size) void
        +printResult(gameResult) void
    }
    class SDLRenderer {
        +init(config) void
        +displayBoard(board, size) void
        +showResult(winner, is_bot, winLine) void
    }

    class I_Interaction {
        <<interface>>
        +init(config) void*
        +selectSize(size, onChanged) bool*
        +selectGoal(goal, size, onChanged) bool*
        +selectEndRule(rule, onChanged) bool*
        +selectGameMode(mode, onChanged) bool*
        +selectBotLevel(levels, index, onChanged) bool*
        +getPlayerMove(row, col, onIdle) bool*
        +close() void*
    }
    class TerminalInteraction
    class SDLInteraction

    class Bot {
        <<abstract>>
        #BotLevel level
        #char symbol
        #char op_symbol
        +getMove(board, size, goal, rule) pII*
    }
    class BotLevel1 {
        #random_pick(board, size) pII
        +getMove(board, size, goal, rule) pII
    }
    class BotLevel2 {
        #simple_heuristic(...) pII
        +getMove(board, size, goal, rule) pII
    }
    class BotLevel3 {
        #hard_level(board, size, goal, rule) pII
        +getMove(board, size, goal, rule) pII
    }
    class BotFactory {
        +createBot(level, symbol)$ Bot*
    }

    I_Renderer <|.. TerminalRenderer
    I_Renderer <|.. SDLRenderer
    I_Interaction <|.. TerminalInteraction
    I_Interaction <|.. SDLInteraction
    Bot <|-- BotLevel1
    BotLevel1 <|-- BotLevel2
    BotLevel2 <|-- BotLevel3
    BotFactory ..> Bot : creates
```

1. **Encapsulation:** `Engine` keeps `config`, `iRenderer`, `iInteraction`, and `gameSetup` private; `Bot` keeps `level`, `symbol`, and `op_symbol` protected; concrete renderers and interactions encapsulate internal SDL handles, font/texture caches, and `std::cin` backup pointers.
2. **Abstraction:** `I_Renderer`, `I_Interaction`, and `Bot` define pure virtual contracts so `Engine` operates on high-level operations (`displayBoard`, `getPlayerMove`, `getMove`) without knowing ANSI escape codes, SDL textures, or bot internals.
3. **Inheritance:** `TerminalRenderer`/`SDLRenderer` inherit from `I_Renderer`; `TerminalInteraction`/`SDLInteraction` inherit from `I_Interaction`; bot difficulty levels form a progressive chain (`Bot` → `BotLevel1` → `BotLevel2` → `BotLevel3`), allowing higher tiers to reuse lower-tier helpers (`random_pick`, fallback `getMove`).
4. **Polymorphism:** `main()` selects concrete renderer/interaction objects at runtime, and `BotFactory::createBot()` returns `Bot*` instances dispatched through virtual `getMove(...)` calls in `Engine::playGame()`.

---

## 4. Bot Algorithms and `BotFactory`

`BotFactory::createBot(BotLevel level, const char& symbol)` encapsulates instantiation for `EASY`, `MEDIUM`, and `HARD` tiers and returns `nullptr` for invalid levels. All bots draw randomness from the shared `std::mt19937 generator(RANDOM_SEED)` (`8702`) in `src/game/setup.h` for reproducible behavior.

| Tier | Class | Algorithm (Actual Implementation) |
| :--- | :--- | :--- |
| `EASY` | `BotLevel1` | **`random_pick`:** Collects all empty `'-'` cells and picks one uniformly at random using `std::uniform_int_distribution` with the shared seeded `generator`. Returns `{-1, -1}` if no empty cell remains. |
| `MEDIUM` | `BotLevel2` | **`simple_heuristic`:** (1) Scans all empty cells for an immediate winning move under the active `EndRule` via `Logic::checkWin`; (2) scans to block an immediate opponent win; (3) otherwise scores cells using adjacent friendly/opponent piece counts (`+15` / `+10` per direction), Manhattan distance to board center, and small random noise to avoid repetitive openings; (4) falls back to `random_pick` if needed. |
| `HARD` | `BotLevel3` | **`hard_level`:** A **1-ply pattern-evaluation heuristic** (not deep minimax or tree search). For every empty cell, evaluates both offensive (`symbol`) and defensive (`op_symbol`) scores using: immediate win verification via `Logic::checkWin` under the active `EndRule` (skipping `consecutive >= goal` scoring when `!immediateWin`), 4-direction consecutive-run scoring honoring board edges as open (consistent with `Logic::isEmptyHead`), a guarded `goal > 3` run branch, open-three/open-four fork bonuses, and center proximity tie-breaking. Returns immediate wins directly, prioritizes blocking opponent immediate wins (`2000000`), and falls back to `BotLevel2::getMove` if no candidate is returned. |

---

## 5. Runtime Data Flow and Game Loop

```mermaid
%% Sequence Diagram: Typical turn execution flow across Engine, Logic, Bot, and UI
sequenceDiagram
    participant Main as main()
    participant Eng as Engine
    participant Int as I_Interaction
    participant Ren as I_Renderer
    participant Log as Logic
    participant Bot as Bot (via BotFactory)

    Main->>Eng: init()
    Eng->>Int: init(config)
    Eng->>Ren: init(config)

    Main->>Eng: startGame()
    Eng->>Int: selectSize / selectGoal / selectEndRule / selectGameMode / selectBotLevel
    Eng->>Log: initBoard(board, size)

    Main->>Eng: playGame()
    loop Until win or draw
        opt Interactive mode
            Eng->>Ren: displayBoard(board, size)
            Eng->>Ren: showPlayer(player, is_bot) / showTurnAnimationFrame(...)
        end
        alt Human turn
            loop Until valid move
                Eng->>Int: getPlayerMove(&row, &col, onIdle)
                Eng->>Log: isValidMove(board, size, row, col)
            end
        else Bot turn
            Eng->>Bot: getMove(board, size, goal, rule) (timed via measureExecutionTime)
            Bot->>Log: checkWin(...) (Lv2/Lv3 evaluation)
            Bot-->>Eng: (row, col)
        end
        Eng->>Log: makeMove(board, row, col, symbol)
        opt Interactive mode
            Eng->>Ren: showMove(row, col, player, is_bot, level)
        end
        Eng->>Log: checkWin(board, size, symbol, goal, rule) / checkDraw(board, size)
    end
    Eng-->>Main: GameResult{winner, isBot, turns}

    Main->>Eng: endGame(gameResult)
    alt Judge mode
        Eng->>Ren: printResult(gameResult)
    else Interactive mode
        Eng->>Ren: showResult(winner, isBot, winLine)
    end
    Main->>Eng: close()
```

---

## 6. Error Handling and Known Design Trade-Offs

### Error Handling
- **Malformed / Truncated Input:** `TerminalInteraction` validates numeric ranges and catches `std::stoi` errors; `Engine` checks `usesStdin` EOF/fail states during non-interactive judge runs and throws `std::runtime_error` (caught in `main.cpp`, exiting with code `1`) to avoid infinite retry loops on truncated input files. `SDLInteraction` guards numeric conversions with `safeStoi` (`try/catch`).
- **Exceptions:** `QuitException` signals voluntary exit (window close / quit key); `NotImplementedException` guards unimplemented paths; `std::runtime_error` signals premature judge input EOF. All are caught cleanly in `src/main.cpp` so `close()` and heap cleanups always execute.
- **Null / Invalid Bot Level:** `BotFactory::createBot` returns `nullptr` for invalid `BotLevel` values, and `Engine` validates the pointer before play.
- **Missing Optional SDL2 Assets:** `SDLAudio` and `SDLRenderer` degrade gracefully when optional media files are absent (skipping missing audio clips / falling back to system fonts where available).

### Known Coupling / SOLID Trade-Offs
- **`Engine` and `gui_flag`:** `Engine` still inspects `config->gui_flag` to handle SDL-specific menu ordering (e.g., title screen/settings loop and mode-before-board prompt order) and pacing delays.
- **Interface Segregation (`I_Interaction`):** GUI-only methods (`selectTitleAction`, `selectSettings`) reside on the shared interface and are implemented as no-ops in `TerminalInteraction`.
- **Single Responsibility (`SDLRenderer`):** `SDLRenderer::showResult` embeds an `SDL_PollEvent` loop waiting for dismissal, and `SDLRenderer` logs brief status lines to `std::cout`.
