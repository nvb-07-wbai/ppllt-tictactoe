/**
 * Setup header file
 */
#pragma once

#include <exception>
#include <random>
#include <string>
#include <utility>

// ---------- Global Flags & Constants ----------
inline const bool TIME_ENABLED = true;
inline const int RANDOM_SEED = 8702;

inline const int BOARD_N_MIN = 3;
inline const int BOARD_N_MAX = 12;

// ---------- Enums ----------
enum class BotLevel {
    EASY,
    MEDIUM,
    HARD,
    INVALID_LV
};

inline std::string botToString(int v) {
    switch (static_cast<BotLevel>(v)) {
        case BotLevel::EASY:
            return "EASY";
        case BotLevel::MEDIUM:
            return "MEDIUM";
        case BotLevel::HARD:
            return "HARD";
        default:
            return "?";
    }
}

enum class GameMode {
    PVP,
    PVE,
    EVE
};

inline std::string modeToString(int v) {
    switch (static_cast<GameMode>(v)) {
        case GameMode::PVP:
            return "PVP";
        case GameMode::PVE:
            return "PVE";
        case GameMode::EVE:
            return "EVE";
        default:
            return "?";
    }
}

enum class SelectType {
    TITLE_UI,
    SETTINGS_UI,
    SIZE_UI,
    GOAL_UI,
    RULE_UI,
    GAME_MODE_UI,
    BOT_LEVEL_UI,
    PLAYER_UI,
    MUL_BOT_LEVEL_UI
};

constexpr int NO_CONTEXT = -1;

enum class TitleAction {
    START_GAME,
    SETTINGS,
    INVALID_TITLE_ACTION
};

enum class EndRule {
    NONE,
    OPEN_ONE,
    OPEN_TWO
};

inline std::string ruleToString(int v) {
    switch (static_cast<EndRule>(v)) {
        case EndRule::NONE:
            return "NONE";
        case EndRule::OPEN_ONE:
            return "OPEN_ONE";
        case EndRule::OPEN_TWO:
            return "OPEN_TWO";
        default:
            return "?";
    }
}

// ---------- Random ----------
// Shared seeded generator so bot games remain reproducible across runs.
inline std::mt19937 generator(RANDOM_SEED);

// ---------- Types ----------
using pII = std::pair<int, int>;

struct GameSetup {
    char board[BOARD_N_MAX][BOARD_N_MAX];
    int size;
    int goal;
    EndRule rule = EndRule::OPEN_TWO;
    GameMode mode = GameMode::PVP;
    BotLevel levels[2] = {BotLevel::EASY, BotLevel::EASY};
};

constexpr int DRAW_RESULT = -1;

struct GameResult {
    int winner;  // 0 or 1 for player win, -1 for draw
    bool isBot;
    int turns;

    GameResult(int _winner, bool _isBot, int _turns)
        : winner(_winner), isBot(_isBot), turns(_turns) {}
};

class QuitException : public std::exception {
   public:
    const char* what() const noexcept override {
        return "User requested quit";
    }
};

class NotImplementedException : public std::exception {
   public:
    const char* what() const noexcept override {
        return "Functionality not implemented yet";
    }
};
