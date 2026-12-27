/**
 * Terminal Interaction cpp implementation
 */
#include "interaction.h"

#include <cctype>
#include <chrono>
#include <format>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <thread>

#include "../utils/logger.h"

TerminalInteraction::TerminalInteraction() = default;
TerminalInteraction::~TerminalInteraction() = default;

void TerminalInteraction::init(const RunConfig& config) {
    initInteraction(config);
}

void TerminalInteraction::initInteraction(const RunConfig& config) {
    cin_backup = nullptr;

    if (!config.interactive && !config.input_file.empty()) {
        global_file_in.open(config.input_file);
        if (global_file_in.is_open()) {
            cin_backup = std::cin.rdbuf();
            std::cin.rdbuf(global_file_in.rdbuf());
            Logger::log(std::format("redirected cin to: {}", config.input_file));
        } else {
            Logger::log("failed to open input file, using console.", Logger::Level::ERROR);
        }
    }
}

void TerminalInteraction::closeInteraction() {
    if (cin_backup) {
        std::cin.rdbuf(cin_backup);
        cin_backup = nullptr;
        Logger::log("fallback using 'std::cin' input stream.");
    }

    if (global_file_in.is_open()) {
        global_file_in.close();
    }
}

bool TerminalInteraction::validateInput(const std::string& input) {
    if (input.empty()) return false;
    for (char c : input) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

bool TerminalInteraction::getInput(int* val) {
    if (val == nullptr) return false;
    std::string input;
    if (!(std::cin >> input)) return false;
    if (!validateInput(input)) return false;
    try {
        *val = std::stoi(input);
        return true;
    } catch (const std::out_of_range&) {
        return false;
    } catch (const std::invalid_argument&) {
        return false;
    }
}

void TerminalInteraction::pause(int timeout) {
    if (timeout > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(timeout));
        return;
    }

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

bool TerminalInteraction::selectTitleAction(TitleAction* action) {
    if (!action) return false;
    *action = TitleAction::START_GAME;
    return true;
}

bool TerminalInteraction::selectSettings(int* masterVolume,
                                         int* characterVolume,
                                         int* gameVolume,
                                         int* musicVolume) {
    (void)masterVolume;
    (void)characterVolume;
    (void)gameVolume;
    (void)musicVolume;
    return true;
}

bool TerminalInteraction::selectSize(int* size,
                                     std::function<void(int)> onInputChanged) {
    (void)onInputChanged;
    if (size == nullptr) return false;
    int temp = 0;
    if (!getInput(&temp)) return false;
    if (temp < BOARD_N_MIN || temp > BOARD_N_MAX) return false;
    *size = temp;
    return true;
}

bool TerminalInteraction::selectGoal(int* goal, const int size,
                                     std::function<void(int)> onInputChanged) {
    (void)onInputChanged;
    if (goal == nullptr) return false;
    int temp = 0;
    if (!getInput(&temp)) return false;
    if (temp < 3 || temp > size) return false;
    *goal = temp;
    return true;
}

bool TerminalInteraction::selectEndRule(EndRule* rule,
                                        std::function<void(int)> onInputChanged) {
    (void)onInputChanged;
    if (rule == nullptr) return false;
    int temp = 0;
    if (!getInput(&temp)) return false;
    if (temp < 1 || temp > 3) return false;
    *rule = static_cast<EndRule>(temp - 1);
    return true;
}

bool TerminalInteraction::selectGameMode(GameMode* mode,
                                         std::function<void(int)> onInputChanged) {
    (void)onInputChanged;
    if (mode == nullptr) return false;
    int temp = 0;
    if (!getInput(&temp)) return false;
    if (temp < 1 || temp > 3) return false;
    *mode = static_cast<GameMode>(temp - 1);
    return true;
}

bool TerminalInteraction::selectBotLevel(BotLevel* levels, const int index,
                                         std::function<void(int)> onInputChanged) {
    (void)onInputChanged;
    if (levels == nullptr) return false;
    if (index < 0 || index > 1) return false;
    int temp = 0;
    if (!getInput(&temp)) return false;
    if (temp < 1 || temp > 3) return false;
    levels[index] = static_cast<BotLevel>(temp - 1);
    return true;
}

bool TerminalInteraction::getPlayerMove(int* row,
                                        int* col,
                                        std::function<void()> onIdle) {
    (void)onIdle;
    if (row == nullptr || col == nullptr) return false;
    return getInput(row) && getInput(col);
}

void TerminalInteraction::close() {
    closeInteraction();
}
