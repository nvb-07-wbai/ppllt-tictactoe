/**
 * Bot Level 1 (Easy) cpp implementation
 */
#include "bot_lv1.h"

#include <random>
#include <vector>

#include "../../utils/logger.h"

BotLevel1::BotLevel1(const BotLevel& _level, const char& _symbol)
    : Bot(_level, _symbol) {
}

BotLevel1::~BotLevel1() = default;

pII BotLevel1::getMove(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule) {
    (void)goal;
    (void)rule;
    return random_pick(board, size);
}

pII BotLevel1::random_pick(char board[][BOARD_N_MAX], const int size) {
    std::vector<pII> empty_cells;
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (board[r][c] == '-') {
                empty_cells.push_back({r, c});
            }
        }
    }

    if (empty_cells.empty()) {
        Logger::log("random_pick: no empty cells available", Logger::Level::WARNING);
        return {-1, -1};
    }

    std::uniform_int_distribution<int> dist(0, static_cast<int>(empty_cells.size()) - 1);
    return empty_cells[dist(generator)];
}
