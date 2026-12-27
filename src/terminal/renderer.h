/**
 * Terminal Renderer header file
 */
#pragma once

#include "../game/interface/i_renderer.h"

class TerminalRenderer : public I_Renderer {
   private:
    int selectedSize = BOARD_N_MIN;
    int selectedGoal = 3;
    EndRule selectedRule = EndRule::OPEN_TWO;
    GameMode selectedMode = GameMode::PVP;
    BotLevel selectedLevels[2] = {BotLevel::EASY, BotLevel::EASY};
    int renderedTurns = 0;
    pII lastX = {-1, -1};
    pII lastO = {-1, -1};
    int nextMultiBotLevelSlot = 0;

   public:
    TerminalRenderer();
    ~TerminalRenderer() override;

    void init(const RunConfig& config) override;
    void clearScreen() override;
    void showSelectMenu(SelectType selectType, int context = NO_CONTEXT) override;
    void showInvalidSelect(SelectType selectType, int context = NO_CONTEXT) override;
    void showValidSelect(SelectType selectType, int context = NO_CONTEXT) override;
    void displayBoard(const char board[][BOARD_N_MAX], const int size) override;
    void showMove(const int row,
                  const int col,
                  const int player = NO_CONTEXT,
                  const bool is_bot = false,
                  const BotLevel level = BotLevel::INVALID_LV) override;
    void showInvalidMove() override;
    void showPlayer(const int player, const bool is_bot) override;
    void showTurnAnimationFrame(const int player,
                                const bool is_bot,
                                const BotLevel level = BotLevel::INVALID_LV) override;
    void showResult(const int winner, const bool is_bot, const WinLine* winLine = nullptr) override;
    void printResult(const GameResult& gameResult) override;
    void close() override;
};
