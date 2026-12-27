/**
 * Terminal Interaction header file
 */
#pragma once

#include <fstream>

#include "../game/interface/i_interaction.h"
#include "../game/setup.h"
#include "../utils/config.h"

class TerminalInteraction : public I_Interaction {
   private:
    std::ifstream global_file_in;
    std::streambuf* cin_backup = nullptr;

   public:
    TerminalInteraction();
    ~TerminalInteraction() override;

    void init(const RunConfig& config) override;
    void initInteraction(const RunConfig& config);
    void closeInteraction();

    bool validateInput(const std::string& input);
    bool getInput(int* val);

    void pause(int timeout = 0) override;
    bool selectTitleAction(TitleAction* action) override;
    bool selectSettings(int* masterVolume,
                        int* characterVolume,
                        int* gameVolume,
                        int* musicVolume) override;
    bool selectSize(int* size,
                    std::function<void(int)> onInputChanged = {}) override;
    bool selectGoal(int* goal, const int size,
                    std::function<void(int)> onInputChanged = {}) override;
    bool selectEndRule(EndRule* rule,
                       std::function<void(int)> onInputChanged = {}) override;
    bool selectGameMode(GameMode* mode,
                        std::function<void(int)> onInputChanged = {}) override;
    bool selectBotLevel(BotLevel* levels, const int index,
                        std::function<void(int)> onInputChanged = {}) override;
    bool getPlayerMove(int* row,
                       int* col,
                       std::function<void()> onIdle = {}) override;
    void close() override;
};
