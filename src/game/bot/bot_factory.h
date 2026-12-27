/**
 * Bot Factory header file
 */
#pragma once

#include "../setup.h"
#include "bot.h"

class BotFactory {
   public:
    // Creates a bot for the requested level; returns nullptr for invalid levels.
    static Bot* createBot(BotLevel level, const char& symbol);
};
