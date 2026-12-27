/**
 * Lightweight C++20 unit test suite for core game logic, bots, factory, and CLI config.
 */
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "../src/game/bot/bot_factory.h"
#include "../src/game/bot/bot_lv1.h"
#include "../src/game/bot/bot_lv2.h"
#include "../src/game/bot/bot_lv3.h"
#include "../src/game/logic.h"
#include "../src/game/setup.h"
#include "../src/utils/config.h"

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const std::string& name) {
    if (cond) {
        ++g_passed;
    } else {
        ++g_failed;
        std::cerr << "[FAIL] " << name << "\n";
    }
}

void testLogicBasics() {
    char board[BOARD_N_MAX][BOARD_N_MAX];
    Logic::initBoard(board, 5);
    check(Logic::isValidMove(board, 5, 0, 0), "initBoard cell empty");
    check(!Logic::isValidMove(board, 5, -1, 0), "isValidMove rejects negative row");
    check(!Logic::isValidMove(board, 5, 5, 0), "isValidMove rejects out-of-bounds row");
    check(!Logic::isValidMove(board, 5, 0, 5), "isValidMove rejects out-of-bounds col");
    check(!Logic::checkDraw(board, 5), "empty board is not a draw");

    Logic::makeMove(board, 2, 3, 'X');
    check(board[2][3] == 'X', "makeMove places symbol");
    check(!Logic::isValidMove(board, 5, 2, 3), "occupied cell is invalid move");

    // Fill 3x3 board with no winner to test draw detection
    char drawBoard[BOARD_N_MAX][BOARD_N_MAX];
    const char pattern[3][4] = {
        "XOX",
        "XOO",
        "OXX",
    };
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            drawBoard[r][c] = pattern[r][c];
    check(!Logic::checkWin(drawBoard, 3, 'X', 3, EndRule::NONE), "draw board X does not win");
    check(!Logic::checkWin(drawBoard, 3, 'O', 3, EndRule::NONE), "draw board O does not win");
    check(Logic::checkDraw(drawBoard, 3), "full board with no winner is a draw");
}

void testWinDirectionsAndEndRules() {
    char b[BOARD_N_MAX][BOARD_N_MAX];

    // Horizontal win + getWinLine
    Logic::initBoard(b, 5);
    b[2][1] = b[2][2] = b[2][3] = 'X';
    check(Logic::checkWin(b, 5, 'X', 3, EndRule::OPEN_TWO), "horizontal open-two win");
    auto wl = Logic::getWinLine(b, 5, 'X', 3, EndRule::OPEN_TWO);
    check(wl.has_value() && wl->cells.size() == 3, "getWinLine returns 3 cells for horizontal win");

    // Vertical win
    Logic::initBoard(b, 5);
    b[1][2] = b[2][2] = b[3][2] = 'O';
    check(Logic::checkWin(b, 5, 'O', 3, EndRule::OPEN_TWO), "vertical open-two win");

    // Main diagonal win
    Logic::initBoard(b, 5);
    b[1][1] = b[2][2] = b[3][3] = 'X';
    check(Logic::checkWin(b, 5, 'X', 3, EndRule::OPEN_TWO), "main diagonal open-two win");

    // Anti-diagonal win
    Logic::initBoard(b, 5);
    b[1][3] = b[2][2] = b[3][1] = 'O';
    check(Logic::checkWin(b, 5, 'O', 3, EndRule::OPEN_TWO), "anti-diagonal open-two win");

    // Blocked on one end
    Logic::initBoard(b, 5);
    b[2][0] = 'O';
    b[2][1] = b[2][2] = b[2][3] = 'X';
    check(!Logic::checkWin(b, 5, 'X', 3, EndRule::OPEN_TWO), "one-end-blocked fails OPEN_TWO");
    check(Logic::checkWin(b, 5, 'X', 3, EndRule::OPEN_ONE), "one-end-blocked passes OPEN_ONE");
    check(Logic::checkWin(b, 5, 'X', 3, EndRule::NONE), "one-end-blocked passes NONE");

    // Blocked on both ends
    Logic::initBoard(b, 5);
    b[2][0] = 'O';
    b[2][1] = b[2][2] = b[2][3] = 'X';
    b[2][4] = 'O';
    check(!Logic::checkWin(b, 5, 'X', 3, EndRule::OPEN_TWO), "both-ends-blocked fails OPEN_TWO");
    check(!Logic::checkWin(b, 5, 'X', 3, EndRule::OPEN_ONE), "both-ends-blocked fails OPEN_ONE");
    check(Logic::checkWin(b, 5, 'X', 3, EndRule::NONE), "both-ends-blocked passes NONE");

    // Board edge semantics: edges treated as open by Logic::isEmptyHead
    Logic::initBoard(b, 3);
    b[0][0] = b[0][1] = b[0][2] = 'X';
    check(Logic::isEmptyHead(b, 3, 0, -1, 'X'), "isEmptyHead treats left edge as open");
    check(Logic::isEmptyHead(b, 3, 0, 3, 'X'), "isEmptyHead treats right edge as open");
    check(Logic::checkWin(b, 3, 'X', 3, EndRule::OPEN_TWO), "edge-to-edge 3-in-a-row passes OPEN_TWO");
}

void testBotFactory() {
    std::unique_ptr<Bot> easy(BotFactory::createBot(BotLevel::EASY, 'X'));
    std::unique_ptr<Bot> med(BotFactory::createBot(BotLevel::MEDIUM, 'O'));
    std::unique_ptr<Bot> hard(BotFactory::createBot(BotLevel::HARD, 'X'));
    std::unique_ptr<Bot> invalid(BotFactory::createBot(BotLevel::INVALID_LV, 'X'));

    check(easy != nullptr && dynamic_cast<BotLevel1*>(easy.get()) != nullptr, "BotFactory EASY -> BotLevel1");
    check(med != nullptr && dynamic_cast<BotLevel2*>(med.get()) != nullptr, "BotFactory MEDIUM -> BotLevel2");
    check(hard != nullptr && dynamic_cast<BotLevel3*>(hard.get()) != nullptr, "BotFactory HARD -> BotLevel3");
    check(invalid == nullptr, "BotFactory INVALID_LV -> nullptr");
}

void testBotDeterminismAndLegality() {
    char b[BOARD_N_MAX][BOARD_N_MAX];
    Logic::initBoard(b, 5);

    generator.seed(RANDOM_SEED);
    BotLevel1 b1a(BotLevel::EASY, 'X');
    pII m1a = b1a.getMove(b, 5, 3, EndRule::OPEN_TWO);

    generator.seed(RANDOM_SEED);
    BotLevel1 b1b(BotLevel::EASY, 'X');
    pII m1b = b1b.getMove(b, 5, 3, EndRule::OPEN_TWO);
    check(Logic::isValidMove(b, 5, m1a.first, m1a.second), "BotLevel1 produces legal move");
    check(m1a == m1b, "BotLevel1 deterministic with RANDOM_SEED");

    generator.seed(RANDOM_SEED);
    BotLevel2 b2a(BotLevel::MEDIUM, 'X');
    pII m2a = b2a.getMove(b, 5, 3, EndRule::OPEN_TWO);

    generator.seed(RANDOM_SEED);
    BotLevel2 b2b(BotLevel::MEDIUM, 'X');
    pII m2b = b2b.getMove(b, 5, 3, EndRule::OPEN_TWO);
    check(Logic::isValidMove(b, 5, m2a.first, m2a.second), "BotLevel2 produces legal move");
    check(m2a == m2b, "BotLevel2 deterministic with RANDOM_SEED");

    generator.seed(RANDOM_SEED);
    BotLevel3 b3a(BotLevel::HARD, 'X');
    pII m3a = b3a.getMove(b, 5, 3, EndRule::OPEN_TWO);

    generator.seed(RANDOM_SEED);
    BotLevel3 b3b(BotLevel::HARD, 'X');
    pII m3b = b3b.getMove(b, 5, 3, EndRule::OPEN_TWO);
    check(Logic::isValidMove(b, 5, m3a.first, m3a.second), "BotLevel3 produces legal move");
    check(m3a == m3b, "BotLevel3 deterministic with RANDOM_SEED");
}

void testBotWinBlockAndEndRuleCompliance() {
    char b[BOARD_N_MAX][BOARD_N_MAX];

    // Immediate win detection (Lv2 & Lv3)
    Logic::initBoard(b, 5);
    b[2][1] = 'X';
    b[2][2] = 'X';
    BotLevel2 lv2w(BotLevel::MEDIUM, 'X');
    BotLevel3 lv3w(BotLevel::HARD, 'X');
    pII mw2 = lv2w.getMove(b, 5, 3, EndRule::OPEN_TWO);
    pII mw3 = lv3w.getMove(b, 5, 3, EndRule::OPEN_TWO);
    check(mw2 == pII{2, 0} || mw2 == pII{2, 3}, "BotLevel2 takes immediate win");
    check(mw3 == pII{2, 0} || mw3 == pII{2, 3}, "BotLevel3 takes immediate win");

    // Immediate block detection (Lv2 & Lv3)
    Logic::initBoard(b, 5);
    b[1][1] = 'O';
    b[1][2] = 'O';
    b[0][0] = 'X';
    BotLevel2 lv2b(BotLevel::MEDIUM, 'X');
    BotLevel3 lv3b(BotLevel::HARD, 'X');
    pII mb2 = lv2b.getMove(b, 5, 3, EndRule::OPEN_TWO);
    pII mb3 = lv3b.getMove(b, 5, 3, EndRule::OPEN_TWO);
    check(mb2 == pII{1, 0} || mb2 == pII{1, 3}, "BotLevel2 blocks opponent win");
    check(mb3 == pII{1, 0} || mb3 == pII{1, 3}, "BotLevel3 blocks opponent win");

    // Regression test: BotLevel3 must NOT play a blocked non-winning 3-in-a-row under OPEN_TWO
    // when the opponent has a real immediate winning move!
    Logic::initBoard(b, 5);
    // X line on row 0 is blocked at (0,0) by 'O'; completing (0,3) gives 3 X's but fails OPEN_TWO!
    b[0][0] = 'O';
    b[0][1] = 'X';
    b[0][2] = 'X';
    // O has an open-two threat on row 3: (3,1)='O', (3,2)='O' -> (3,0) or (3,3) wins for O immediately!
    b[3][1] = 'O';
    b[3][2] = 'O';
    BotLevel3 lv3r(BotLevel::HARD, 'X');
    pII mr = lv3r.getMove(b, 5, 3, EndRule::OPEN_TWO);
    check(mr == pII{3, 0} || mr == pII{3, 3},
          "BotLevel3 ignores blocked 3-in-a-row under OPEN_TWO and blocks opponent real win");
}

void testParseArgs() {
    {
        char a0[] = "game.exe";
        char a1[] = "-j";
        char a2[] = "-i";
        char a3[] = "input.txt";
        char a4[] = "-g";
        char a5[] = "-v";
        char a6[] = "-l";
        char a7[] = "custom.log";
        char* argv[] = {a0, a1, a2, a3, a4, a5, a6, a7};
        RunConfig cfg = parseArgs(8, argv);
        check(cfg.judge_mode, "parseArgs -j sets judge_mode");
        check(!cfg.interactive, "parseArgs -j disables interactive");
        check(cfg.input_file == "input.txt", "parseArgs -i sets input_file");
        check(cfg.gui_flag, "parseArgs -g sets gui_flag");
        check(cfg.verbose_flag, "parseArgs -v sets verbose_flag");
        check(cfg.to_file && cfg.log_file == "custom.log", "parseArgs -l sets log_file");
    }
    {
        char a0[] = "game.exe";
        char a1[] = "-l";
        char a2[] = "";
        char* argv[] = {a0, a1, a2};
        RunConfig cfg = parseArgs(3, argv);
        check(!cfg.to_file && cfg.log_file.empty(), "parseArgs -l \"\" disables file logging");
    }
    {
        char a0[] = "game.exe";
        char a1[] = "-l";
        char* argv[] = {a0, a1};
        RunConfig cfg = parseArgs(2, argv);
        check(!cfg.to_file && cfg.log_file.empty(), "parseArgs trailing -l disables file logging");
    }
    {
        char a0[] = "game.exe";
        char a1[] = "--help";
        char* argv[] = {a0, a1};
        RunConfig cfg = parseArgs(2, argv);
        check(cfg.is_help, "parseArgs --help sets is_help");
    }
}

}  // namespace

int main() {
    testLogicBasics();
    testWinDirectionsAndEndRules();
    testBotFactory();
    testBotDeterminismAndLegality();
    testBotWinBlockAndEndRuleCompliance();
    testParseArgs();

    std::cout << "Tests passed: " << g_passed << ", failed: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
}
