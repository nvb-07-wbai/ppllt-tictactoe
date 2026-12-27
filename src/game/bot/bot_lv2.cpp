/**
 * Bot Level 2 (Medium) cpp implementation
 */
#include "bot_lv2.h"

#include <cmath>
#include <limits>
#include <random>

#include "../logic.h"

BotLevel2::BotLevel2(const BotLevel& _level, const char& _symbol)
    : BotLevel1(_level, _symbol) {
}

BotLevel2::~BotLevel2() = default;

pII BotLevel2::getMove(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule) {
    return simple_heuristic(board, size, goal, rule, symbol, op_symbol);
}

pII BotLevel2::simple_heuristic(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule, const char botSymbol, const char playerSymbol) {
    auto tryWin = [&](char sym) -> pII {
        for (int r = 0; r < size; ++r) {
            for (int c = 0; c < size; ++c) {
                if (board[r][c] == '-') {
                    board[r][c] = sym;
                    bool win = Logic::checkWin(board, size, sym, goal, rule);
                    board[r][c] = '-';
                    if (win) return {r, c};
                }
            }
        }
        return {-1, -1};
    };

    pII move = tryWin(botSymbol);
    if (move.first != -1) return move;

    move = tryWin(playerSymbol);
    if (move.first != -1) return move;

    int pieceCount = 0;
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (board[r][c] != '-') pieceCount++;
        }
    }

    const int dx[4] = {0, 1, 1, 1};
    const int dy[4] = {1, 0, 1, -1};

    int noiseRange = (pieceCount < 6) ? 30 : 5;
    std::uniform_int_distribution<int> noise(0, noiseRange);

    int bestScore = std::numeric_limits<int>::min();
    int tieCount = 0;
    pII bestMove = {-1, -1};

    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (board[r][c] != '-') continue;

            int score = 0;
            for (int dir = 0; dir < 4; ++dir) {
                int botAdj = 0;
                int playerAdj = 0;
                for (int step : {-1, 1}) {
                    int nx = r + step * dx[dir];
                    int ny = c + step * dy[dir];
                    if (nx >= 0 && nx < size && ny >= 0 && ny < size) {
                        if (board[nx][ny] == botSymbol) {
                            botAdj++;
                        } else if (board[nx][ny] == playerSymbol) {
                            playerAdj++;
                        }
                    }
                }
                score += botAdj * 15 + playerAdj * 10;
            }

            int centerDist = std::abs(r - size / 2) + std::abs(c - size / 2);
            int totalScore = score * 10 - centerDist * 3 + noise(generator);

            if (totalScore > bestScore) {
                bestScore = totalScore;
                bestMove = {r, c};
                tieCount = 1;
            } else if (totalScore == bestScore) {
                tieCount++;
                // Reservoir sampling breaks ties uniformly.
                if (std::uniform_int_distribution<int>(0, tieCount - 1)(generator) == 0) {
                    bestMove = {r, c};
                }
            }
        }
    }

    if (bestMove.first != -1) return bestMove;
    return random_pick(board, size);
}
