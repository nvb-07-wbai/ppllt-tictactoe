/**
 * Logic cpp implementation
 */
#include "logic.h"

void Logic::initBoard(char board[][BOARD_N_MAX], const int size) {
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            board[r][c] = '-';
        }
    }
}

bool Logic::isValidMove(const char board[][BOARD_N_MAX], const int size, const int row, const int col) {
    if (row < 0 || row >= size || col < 0 || col >= size) return false;
    return board[row][col] == '-';
}

void Logic::makeMove(char board[][BOARD_N_MAX], const int row, const int col, const char symbol) {
    board[row][col] = symbol;
}

bool Logic::isEmptyHead(const char board[][BOARD_N_MAX], const int size, int x, int y, const char symbol) {
    // Out-of-bounds board edges are treated as open ends per the assignment spec.
    if (x < 0 || x >= size || y < 0 || y >= size) return true;
    return board[x][y] == '-' || board[x][y] == symbol;
}

bool Logic::checkWin(char board[][BOARD_N_MAX], const int size, const char symbol, const int goal, EndRule rule) {
    return getWinLine(board, size, symbol, goal, rule).has_value();
}

bool Logic::checkDraw(char board[][BOARD_N_MAX], const int size) {
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (board[r][c] == '-') return false;
        }
    }
    return true;
}

std::optional<WinLine> Logic::getWinLine(
    const char board[][BOARD_N_MAX],
    const int size,
    const char symbol,
    const int goal,
    EndRule rule) {
    const int dx[4] = {0, 1, 1, 1};
    const int dy[4] = {1, 0, 1, -1};

    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (board[r][c] != symbol) continue;

            for (int dir = 0; dir < 4; ++dir) {
                std::vector<std::pair<int, int>> cells;

                for (int i = 0; i < goal; ++i) {
                    int nx = r + i * dx[dir];
                    int ny = c + i * dy[dir];

                    if (nx >= 0 && nx < size && ny >= 0 && ny < size && board[nx][ny] == symbol) {
                        cells.push_back({nx, ny});
                    } else {
                        break;
                    }
                }

                if (static_cast<int>(cells.size()) == goal) {
                    int prevX = r - dx[dir];
                    int prevY = c - dy[dir];
                    int nextX = r + goal * dx[dir];
                    int nextY = c + goal * dy[dir];

                    bool end1 = isEmptyHead(board, size, prevX, prevY, symbol);
                    bool end2 = isEmptyHead(board, size, nextX, nextY, symbol);

                    bool win = false;
                    if (rule == EndRule::OPEN_TWO) {
                        win = end1 && end2;
                    } else if (rule == EndRule::OPEN_ONE) {
                        win = end1 || end2;
                    } else {
                        win = true;
                    }

                    if (win) {
                        return WinLine{std::move(cells)};
                    }
                }
            }
        }
    }

    return std::nullopt;
}
