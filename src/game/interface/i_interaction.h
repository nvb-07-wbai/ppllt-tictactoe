/**
 * I_Interaction header file
 */
#pragma once

#include <functional>

#include "../../utils/config.h"
#include "../setup.h"

class I_Interaction {
   public:
    I_Interaction();
    virtual ~I_Interaction();

    virtual void init(const RunConfig& config) = 0;
    virtual void pause(int timeout = 0) = 0;

    virtual bool selectTitleAction(TitleAction* action) = 0;
    virtual bool selectSettings(int* masterVolume,
                                int* characterVolume,
                                int* gameVolume,
                                int* musicVolume) = 0;

    virtual bool selectSize(int* size,
                            std::function<void(int)> onInputChanged = {}) = 0;
    virtual bool selectGoal(int* goal, const int size,
                            std::function<void(int)> onInputChanged = {}) = 0;
    virtual bool selectEndRule(EndRule* rule,
                               std::function<void(int)> onInputChanged = {}) = 0;
    virtual bool selectGameMode(GameMode* mode,
                                std::function<void(int)> onInputChanged = {}) = 0;
    virtual bool selectBotLevel(BotLevel* levels, const int index,
                                std::function<void(int)> onInputChanged = {}) = 0;
    virtual bool getPlayerMove(int* row,
                               int* col,
                               std::function<void()> onIdle = {}) = 0;
    virtual void close() = 0;
};
