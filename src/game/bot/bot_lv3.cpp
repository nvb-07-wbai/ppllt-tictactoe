/**
 * Bot Level 3 (Hard) cpp implementation
 */
#include "bot_lv3.h"

#include <cmath>
#include <random>

#include "../logic.h"

BotLevel3::BotLevel3(const BotLevel& _level, const char& _symbol)
    : BotLevel2(_level, _symbol) {
}

BotLevel3::~BotLevel3() = default;

pII BotLevel3::getMove(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule) {
    pII move = hard_level(board, size, goal, rule);
    if (move.first != -1) return move;

    return BotLevel2::getMove(board, size, goal, rule);
}

pII BotLevel3::hard_level(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule) {
    const int dx[4] = {0, 1, 1, 1};
    const int dy[4] = {1, 0, 1, -1};

    auto evaluatePattern = [&](int r, int c, char sym) -> int {
        board[r][c] = sym;
        bool immediateWin = Logic::checkWin(board, size, sym, goal, rule);
        board[r][c] = '-';
        if (immediateWin) return 1000000;

        int score = 0;
        int open_threes = 0;
        int open_fours = 0;

        for (int dir = 0; dir < 4; ++dir) {
            int consecutive = 1;
            int blocks = 0;

            int x1 = r + dx[dir];
            int y1 = c + dy[dir];
            while (x1 >= 0 && x1 < size && y1 >= 0 && y1 < size && board[x1][y1] == sym) {
                consecutive++;
                x1 += dx[dir];
                y1 += dy[dir];
            }
            if (!Logic::isEmptyHead(board, size, x1, y1, sym)) blocks++;

            int x2 = r - dx[dir];
            int y2 = c - dy[dir];
            while (x2 >= 0 && x2 < size && y2 >= 0 && y2 < size && board[x2][y2] == sym) {
                consecutive++;
                x2 -= dx[dir];
                y2 -= dy[dir];
            }
            if (!Logic::isEmptyHead(board, size, x2, y2, sym)) blocks++;

            // A full-length line that failed checkWin is blocked under the active EndRule.
            if (consecutive >= goal) continue;
            if (blocks == 2) continue;

            if (consecutive == goal - 1) {
                if (blocks == 0) {
                    score += 50000;
                    open_fours++;
                } else {
                    score += 10000;
                }
            } else if (consecutive == goal - 2) {
                if (blocks == 0) {
                    score += 5000;
                    open_threes++;
                } else {
                    score += 500;
                }
            } else if (goal > 3 && consecutive == goal - 3) {
                score += (blocks == 0) ? 100 : 10;
            }
        }

        if (open_threes >= 2) score += 40000;
        if (open_fours >= 1 && open_threes >= 1) score += 45000;
        if (open_fours >= 2) score += 90000;

        return score;
    };

    int bestScore = -1;
    int tieCount = 0;
    pII bestMove = {-1, -1};

    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (board[r][c] != '-') continue;

            int attackScore = evaluatePattern(r, c, symbol);
            int defenseScore = evaluatePattern(r, c, op_symbol);

            if (attackScore >= 1000000) return {r, c};

            int totalScore;
            if (defenseScore >= 1000000) {
                totalScore = 2000000;
            } else {
                int centerDist = std::abs(r - size / 2) + std::abs(c - size / 2);
                int centerBonus = (size - centerDist) * 2;
                totalScore = attackScore + defenseScore * 2 + centerBonus;
            }

            if (totalScore > bestScore) {
                bestScore = totalScore;
                bestMove = {r, c};
                tieCount = 1;
            } else if (totalScore == bestScore) {
                tieCount++;
                if (std::uniform_int_distribution<int>(0, tieCount - 1)(generator) == 0) {
                    bestMove = {r, c};
                }
            }
        }
    }

    return bestMove;
}
