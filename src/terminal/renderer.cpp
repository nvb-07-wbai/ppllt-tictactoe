/**
 * Terminal Renderer cpp implementation
 */
#include "renderer.h"

#include <iostream>
#include <string>

#include "../game/setup.h"
#include "../utils/config.h"

namespace {
const std::string RESET = "\033[0m";

const std::string BORDER = "\033[97m";
const std::string COLOR_X = "\033[1;32m";
const std::string COLOR_O = "\033[1;31m";
const std::string HL_X = "\033[42;1;97m";
const std::string HL_O = "\033[41;1;97m";

const std::string TITLE_C = "\033[1;96m";
const std::string PROMPT_C = "\033[1;97m";
const std::string OPT_C = "\033[1;93m";
const std::string INFO_C = "\033[96m";
const std::string WARN_C = "\033[1;41;37m";
const std::string OK_C = "\033[1;32m";
}  // namespace

TerminalRenderer::TerminalRenderer() : I_Renderer() {
}

TerminalRenderer::~TerminalRenderer() = default;

void TerminalRenderer::init(const RunConfig& config) {
    (void)config;
    selectedSize = BOARD_N_MIN;
    selectedGoal = 3;
    selectedRule = EndRule::OPEN_TWO;
    selectedMode = GameMode::PVP;
    selectedLevels[0] = BotLevel::EASY;
    selectedLevels[1] = BotLevel::EASY;
    renderedTurns = 0;
    lastX = {-1, -1};
    lastO = {-1, -1};
    nextMultiBotLevelSlot = 0;
}

void TerminalRenderer::clearScreen() {
    std::cout << "\n" << "\x1B[2J\x1B[H" << "\n";
}

void TerminalRenderer::showSelectMenu(SelectType selectType, int context) {
    switch (selectType) {
        case SelectType::TITLE_UI:
            std::cout << TITLE_C
                      << "===============================================\n"
                      << "  >>> Tic-tac-toe [Console v" << VERSION << "] <<<\n"
                      << "===============================================\n\n"
                      << RESET;
            std::cout << PROMPT_C << "  Press Enter to start . . ." << RESET << "\n";
            break;

        case SelectType::SIZE_UI:
            std::cout << PROMPT_C
                      << "> Enter board size N ("
                      << BOARD_N_MIN << " <= N <= " << BOARD_N_MAX << "):\n"
                      << OPT_C << "Choice: " << RESET;
            break;

        case SelectType::GOAL_UI: {
            int maxGoal = (context != NO_CONTEXT) ? context : BOARD_N_MAX;
            std::cout << PROMPT_C
                      << "> Enter win goal (3 <= goal <= "
                      << maxGoal << "):\n"
                      << OPT_C << "Choice: " << RESET;
            break;
        }

        case SelectType::RULE_UI:
            std::cout << PROMPT_C << "> Select win rule:\n"
                      << OPT_C
                      << "  (1) NONE - no open-end check\n"
                      << "  (2) OPEN_ONE - at least one open end\n"
                      << "  (3) OPEN_TWO - two open ends\n"
                      << "Choice: " << RESET;
            break;

        case SelectType::GAME_MODE_UI:
            std::cout << PROMPT_C << "> Select game mode:\n"
                      << OPT_C
                      << "  (1) PvP - Player vs Player\n"
                      << "  (2) PvE - Player vs Bot\n"
                      << "  (3) EvE - Bot vs Bot\n"
                      << "Choice: " << RESET;
            break;

        case SelectType::BOT_LEVEL_UI:
            std::cout << PROMPT_C << "> Select bot difficulty: "
                      << OPT_C << "(1) EASY | (2) MEDIUM | (3) HARD\n"
                      << "Choice: " << RESET;
            break;

        case SelectType::PLAYER_UI:
            std::cout << PROMPT_C << "> Enter your move (row col): " << RESET;
            break;

        case SelectType::MUL_BOT_LEVEL_UI: {
            // Decode packed SDL context (100 + slot*10 + level) or plain 0-based slot index.
            int botIdx = 1;
            if (context >= 100) {
                botIdx = ((context - 100) / 10) + 1;
            } else if (context != NO_CONTEXT) {
                botIdx = context + 1;
            }
            std::cout << PROMPT_C
                      << "> Select difficulty for Bot "
                      << botIdx << ":\n"
                      << OPT_C << "  (1) EASY | (2) MEDIUM | (3) HARD\n"
                      << "Choice: " << RESET;
            break;
        }

        default:
            break;
    }
}

void TerminalRenderer::showInvalidSelect(SelectType selectType, int context) {
    (void)context;
    switch (selectType) {
        case SelectType::SIZE_UI:
            std::cout << WARN_C << " [!] Invalid size! Must be between "
                      << BOARD_N_MIN << " and " << BOARD_N_MAX << ". " << RESET << "\n";
            break;
        case SelectType::GOAL_UI:
            std::cout << WARN_C << " [!] Invalid goal! Must be between 3 and board size. " << RESET << "\n";
            break;
        case SelectType::RULE_UI:
            std::cout << WARN_C << " [!] Invalid rule! Enter 1 (NONE), 2 (OPEN_ONE), or 3 (OPEN_TWO). " << RESET << "\n";
            break;
        case SelectType::GAME_MODE_UI:
            std::cout << WARN_C << " [!] Invalid mode! Enter 1, 2, or 3. " << RESET << "\n";
            break;
        case SelectType::BOT_LEVEL_UI:
        case SelectType::MUL_BOT_LEVEL_UI:
            std::cout << WARN_C << " [!] Invalid level! Enter 1 (EASY), 2 (MEDIUM), or 3 (HARD). " << RESET << "\n";
            break;
        default:
            std::cout << WARN_C << " [!] Invalid input! Please try again. " << RESET << "\n";
            break;
    }
}

void TerminalRenderer::showValidSelect(SelectType selectType, int context) {
    switch (selectType) {
        case SelectType::SIZE_UI:
            selectedSize = context;
            renderedTurns = 0;
            lastX = {-1, -1};
            lastO = {-1, -1};
            std::cout << OK_C << " [V] Board size set to " << context << "x" << context << RESET << "\n\n";
            break;
        case SelectType::GOAL_UI:
            selectedGoal = context;
            std::cout << OK_C << " [V] Win goal set to " << context << RESET << "\n\n";
            break;
        case SelectType::RULE_UI:
            selectedRule = static_cast<EndRule>(context);
            std::cout << OK_C << " [V] Win rule: " << ruleToString(context) << RESET << "\n\n";
            break;
        case SelectType::GAME_MODE_UI: {
            const char* modes[] = {"PvP", "PvE", "EvE"};
            selectedMode = static_cast<GameMode>(context);
            nextMultiBotLevelSlot = 0;
            renderedTurns = 0;
            lastX = {-1, -1};
            lastO = {-1, -1};
            std::cout << OK_C << " [V] Mode: " << modes[context] << RESET << "\n\n";
            break;
        }
        case SelectType::BOT_LEVEL_UI:
            selectedLevels[1] = static_cast<BotLevel>(context);
            std::cout << OK_C << " [V] Bot level: " << botToString(context) << RESET << "\n\n";
            break;
        case SelectType::MUL_BOT_LEVEL_UI: {
            if (nextMultiBotLevelSlot < 0 || nextMultiBotLevelSlot > 1) {
                nextMultiBotLevelSlot = 0;
            }
            selectedLevels[nextMultiBotLevelSlot] = static_cast<BotLevel>(context);
            ++nextMultiBotLevelSlot;
            std::cout << OK_C << " [V] Bot level: " << botToString(context) << RESET << "\n\n";
            break;
        }
        default:
            break;
    }
}

void TerminalRenderer::displayBoard(const char board[][BOARD_N_MAX], const int size) {
    selectedSize = size;

    std::string sideInfo[6];
    int infoCount = 0;
    sideInfo[infoCount++] = "Version : " + VERSION;
    sideInfo[infoCount++] = "Size    : " + std::to_string(size) + "x" + std::to_string(size);
    sideInfo[infoCount++] = "Goal    : " + std::to_string(selectedGoal);
    sideInfo[infoCount++] = "Rule    : " + ruleToString(static_cast<int>(selectedRule));

    std::string modeStr = modeToString(static_cast<int>(selectedMode));
    if (selectedMode == GameMode::PVE) {
        modeStr += " (Bot: " + botToString(static_cast<int>(selectedLevels[1])) + ")";
    } else if (selectedMode == GameMode::EVE) {
        modeStr += " (Bot1: " + botToString(static_cast<int>(selectedLevels[0])) +
                   ", Bot2: " + botToString(static_cast<int>(selectedLevels[1])) + ")";
    }
    sideInfo[infoCount++] = "Mode    : " + modeStr;
    sideInfo[infoCount++] = "Turns   : " + std::to_string(renderedTurns);

    int infoIdx = 0;
    auto printRowEnd = [&](int padding = 0) {
        std::cout << std::string(padding, ' ');
        if (infoIdx < infoCount) {
            std::cout << "        | " << INFO_C << sideInfo[infoIdx++] << RESET;
        }
        std::cout << "\n";
    };

    std::cout << "\n    ";
    for (int c = 0; c < size; ++c) {
        std::cout << BORDER << (c < 10 ? "  " : " ") << c << " " << RESET;
    }
    printRowEnd(1);

    std::cout << BORDER << "    +";
    for (int c = 0; c < size; ++c) std::cout << "---+";
    std::cout << RESET;
    printRowEnd(0);

    for (int r = 0; r < size; ++r) {
        std::cout << BORDER << (r < 10 ? "  " : " ") << r << " |" << RESET;

        for (int c = 0; c < size; ++c) {
            char sym = board[r][c];
            bool isLastX = (lastX.first == r && lastX.second == c);
            bool isLastO = (lastO.first == r && lastO.second == c);

            if (sym == 'X') {
                std::cout << (isLastX ? HL_X : COLOR_X) << " X " << RESET << BORDER << "|" << RESET;
            } else if (sym == 'O') {
                std::cout << (isLastO ? HL_O : COLOR_O) << " O " << RESET << BORDER << "|" << RESET;
            } else {
                std::cout << " - " << BORDER << "|" << RESET;
            }
        }
        printRowEnd(0);

        std::cout << BORDER << "    +";
        for (int c = 0; c < size; ++c) std::cout << "---+";
        std::cout << RESET;
        printRowEnd(0);
    }
    std::cout << "\n";
}

void TerminalRenderer::showPlayer(int player, bool is_bot) {
    std::string name = is_bot ? "Bot" : "Player";
    std::string symbol = (player == 0) ? " (X)" : " (O)";
    std::string color = (player == 0) ? COLOR_X : COLOR_O;

    std::cout << "\033[1;36m>> \033[0m" << color << name << " " << player + 1 << symbol << RESET;
    if (is_bot) {
        std::cout << "\033[3m is thinking...\033[0m\n";
    } else {
        std::cout << " \033[1;33m's turn\033[0m\n";
    }
}

void TerminalRenderer::showTurnAnimationFrame(const int player,
                                              const bool is_bot,
                                              const BotLevel level) {
    (void)level;
    showPlayer(player, is_bot);
}

void TerminalRenderer::showMove(const int row,
                                const int col,
                                const int player,
                                const bool is_bot,
                                const BotLevel level) {
    (void)level;
    if (row >= 0 && row < BOARD_N_MAX && col >= 0 && col < BOARD_N_MAX) {
        if (player == 0) {
            lastX = {row, col};
        } else if (player == 1) {
            lastO = {row, col};
        }
        ++renderedTurns;
    }

    std::string actor = (is_bot ? "Bot " : "Player ");
    if (player != NO_CONTEXT) {
        actor += std::to_string(player + 1);
        actor += (player == 0) ? " (X)" : " (O)";
    } else {
        actor += "?";
    }

    std::cout << " " << OK_C << "[*]" << RESET
              << " " << actor
              << " - Move placed at (\033[1;33m" << row
              << "\033[0m, \033[1;33m" << col << "\033[0m)\n";
}

void TerminalRenderer::showInvalidMove() {
    std::cout << " " << WARN_C << " [!] Invalid move! Please try again. " << RESET << "\n";
}

void TerminalRenderer::showResult(const int winner, const bool is_bot, const WinLine* winLine) {
    (void)winLine;

    std::cout << "\n\033[1;33m========================================\033[0m\n";
    if (winner == DRAW_RESULT) {
        std::cout << "\033[1;35m              IT'S A DRAW!              \033[0m\n";
    } else {
        std::string name = is_bot ? "Bot" : "Player";
        std::string sym = (winner == 0) ? " (X)" : " (O)";
        std::string color = (winner == 0) ? COLOR_X : COLOR_O;
        std::cout << color << "        " << name << " " << winner + 1 << sym
                  << " WINS!        " << RESET << "\n";
    }
    std::cout << "\033[1;33m========================================\033[0m\n\n";
}

void TerminalRenderer::printResult(const GameResult& gameResult) {
    std::cout << gameResult.winner << " " << gameResult.turns << "\n";
}

void TerminalRenderer::close() {
}
