/**
 * Bot Level 3 (Hard) header file
 */
#pragma once

#include "../setup.h"
#include "bot_lv2.h"

class BotLevel3 : public BotLevel2 {
   protected:
    pII hard_level(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule);

   public:
    BotLevel3(const BotLevel& _level, const char& _symbol);
    ~BotLevel3() override;

    pII getMove(char board[][BOARD_N_MAX], const int size, const int goal, EndRule rule) override;
};
