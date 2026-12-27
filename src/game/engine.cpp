/**
 * Engine cpp implementation
 */
#include "engine.h"

#include <chrono>
#include <format>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "../utils/helper.h"
#include "../utils/logger.h"
#include "bot/bot_factory.h"
#include "logic.h"

Engine::Engine(const RunConfig* _config, I_Renderer* _iRenderer, I_Interaction* _iInteraction)
    : config(_config), iRenderer(_iRenderer), iInteraction(_iInteraction) {
}

Engine::~Engine() = default;

void Engine::init() {
    Logger::log("Engine initializing . . .");

    iRenderer->init(*config);
    iInteraction->init(*config);

    Logger::log("Engine initialized!");
}

bool Engine::sanity_check() {
    bool isRendererGood = (iRenderer != nullptr);
    if (!isRendererGood) {
        Logger::log("Interface Renderer is not implemented!", Logger::Level::WARNING);
    }

    bool isInteractionGood = (iInteraction != nullptr);
    if (!isInteractionGood) {
        Logger::log("Interface Interaction is not implemented!", Logger::Level::WARNING);
    }

    return isRendererGood && isInteractionGood;
}

void Engine::startGame() {
    Logger::log("[Engine] Starting game . . .");

    if (!sanity_check()) {
        Logger::log("[Engine] Game stopped!", Logger::Level::ERROR);
        return;
    }

    const bool usesStdin = !config->gui_flag || config->judge_mode;
    auto abortIfEof = [&](const char* stage) {
        if (usesStdin && (std::cin.eof() || std::cin.fail())) {
            Logger::log(std::format("[Engine] Unexpected EOF while reading {}.", stage),
                        Logger::Level::ERROR);
            throw std::runtime_error(std::string("Unexpected EOF while reading ") + stage);
        }
    };

    bool isSelected = false;
    bool selectedModeBeforeBoard = false;
    int masterVolume = 100;
    int characterVolume = 100;
    int gameVolume = 100;
    int musicVolume = 100;

    if (config->interactive) {
        iRenderer->clearScreen();
        iRenderer->showSelectMenu(SelectType::TITLE_UI);

        if (config->gui_flag && !config->judge_mode) {
            bool startSelected = false;
            while (!startSelected) {
                TitleAction titleAction = TitleAction::INVALID_TITLE_ACTION;
                if (!iInteraction->selectTitleAction(&titleAction)) {
                    continue;
                }

                if (titleAction == TitleAction::START_GAME) {
                    startSelected = true;
                } else if (titleAction == TitleAction::SETTINGS) {
                    bool settingsDone = false;
                    // Pack 4 volume sliders (0..100) into one int for I_Renderer::showSelectMenu.
                    auto settingsContext = [&]() {
                        constexpr int BASE = 101;
                        return masterVolume * BASE * BASE * BASE +
                               characterVolume * BASE * BASE +
                               gameVolume * BASE +
                               musicVolume;
                    };
                    while (!settingsDone) {
                        iRenderer->showSelectMenu(SelectType::SETTINGS_UI, settingsContext());
                        settingsDone = iInteraction->selectSettings(&masterVolume,
                                                                    &characterVolume,
                                                                    &gameVolume,
                                                                    &musicVolume);
                    }
                    iRenderer->showSelectMenu(SelectType::TITLE_UI);
                }
            }
        } else {
            iInteraction->pause();
        }
    }

    if (config->interactive && config->gui_flag && !config->judge_mode) {
        do {
            iRenderer->showSelectMenu(SelectType::GAME_MODE_UI);
            isSelected = iInteraction->selectGameMode(
                &gameSetup.mode,
                [&](int inputContext) {
                    iRenderer->showSelectMenu(SelectType::GAME_MODE_UI, inputContext);
                });

            if (!isSelected) {
                iRenderer->showInvalidSelect(SelectType::GAME_MODE_UI, static_cast<int>(gameSetup.mode));
            }
        } while (!isSelected);

        iRenderer->showValidSelect(SelectType::GAME_MODE_UI, static_cast<int>(gameSetup.mode));
        Logger::log(std::format("user input 'game mode' = {}", modeToString(static_cast<int>(gameSetup.mode))),
                    Logger::Level::DEBUG);
        selectedModeBeforeBoard = true;
    }

    gameSetup.size = BOARD_N_MIN;
    do {
        if (config->interactive) {
            iRenderer->showSelectMenu(SelectType::SIZE_UI, gameSetup.size);
        }
        isSelected = iInteraction->selectSize(
            &gameSetup.size,
            [&](int value) {
                iRenderer->showSelectMenu(SelectType::SIZE_UI, value);
            });

        if (!isSelected) {
            abortIfEof("board size");
            if (config->interactive) {
                iRenderer->showInvalidSelect(SelectType::SIZE_UI, gameSetup.size);
            }
        }
    } while (!isSelected);

    if (config->interactive) {
        iRenderer->showValidSelect(SelectType::SIZE_UI, gameSetup.size);
    }
    Logger::log(std::format("user input 'size' = {}", gameSetup.size), Logger::Level::DEBUG);

    gameSetup.goal = 3;
    do {
        if (config->interactive) {
            int goalContext = (config->gui_flag && !config->judge_mode)
                                  ? gameSetup.goal * 100 + gameSetup.size
                                  : gameSetup.size;
            iRenderer->showSelectMenu(SelectType::GOAL_UI, goalContext);
        }
        isSelected = iInteraction->selectGoal(
            &gameSetup.goal,
            gameSetup.size,
            [&](int value) {
                iRenderer->showSelectMenu(SelectType::GOAL_UI, value * 100 + gameSetup.size);
            });

        if (!isSelected) {
            abortIfEof("win goal");
            if (config->interactive) {
                iRenderer->showInvalidSelect(SelectType::GOAL_UI, gameSetup.goal);
            }
        }
    } while (!isSelected);

    if (config->interactive) {
        iRenderer->showValidSelect(SelectType::GOAL_UI, gameSetup.goal);
    }
    Logger::log(std::format("user input 'goal' = {}", gameSetup.goal), Logger::Level::DEBUG);

    if (config->interactive) {
        do {
            int ruleContext = static_cast<int>(gameSetup.rule) + 1;
            if (config->gui_flag && !config->judge_mode) {
                iRenderer->showSelectMenu(SelectType::RULE_UI, ruleContext);
                isSelected = iInteraction->selectEndRule(
                    &gameSetup.rule,
                    [&](int inputContext) {
                        iRenderer->showSelectMenu(SelectType::RULE_UI, inputContext);
                    });
            } else {
                iRenderer->showSelectMenu(SelectType::RULE_UI);
                isSelected = iInteraction->selectEndRule(&gameSetup.rule);
            }

            if (!isSelected) {
                abortIfEof("win rule");
                iRenderer->showInvalidSelect(SelectType::RULE_UI, static_cast<int>(gameSetup.rule));
            }
        } while (!isSelected);

        iRenderer->showValidSelect(SelectType::RULE_UI, static_cast<int>(gameSetup.rule));
    }

    Logger::log(std::format("user input 'rule' = {}", ruleToString(static_cast<int>(gameSetup.rule))),
                Logger::Level::DEBUG);

    if (!selectedModeBeforeBoard) {
        do {
            if (config->interactive) {
                iRenderer->showSelectMenu(SelectType::GAME_MODE_UI);
            }
            isSelected = iInteraction->selectGameMode(&gameSetup.mode);

            if (!isSelected) {
                abortIfEof("game mode");
                if (config->interactive) {
                    iRenderer->showInvalidSelect(SelectType::GAME_MODE_UI, static_cast<int>(gameSetup.mode));
                }
            }
        } while (!isSelected);

        if (config->interactive) {
            iRenderer->showValidSelect(SelectType::GAME_MODE_UI, static_cast<int>(gameSetup.mode));
        }
        Logger::log(std::format("user input 'game mode' = {}", modeToString(static_cast<int>(gameSetup.mode))),
                    Logger::Level::DEBUG);
    }

    if (gameSetup.mode == GameMode::PVE) {
        do {
            if (config->interactive) {
                iRenderer->showSelectMenu(SelectType::BOT_LEVEL_UI, 1);
            }
            isSelected = iInteraction->selectBotLevel(
                gameSetup.levels,
                1,
                [&](int value) {
                    iRenderer->showSelectMenu(SelectType::BOT_LEVEL_UI, value);
                });

            if (!isSelected) {
                abortIfEof("bot level");
                if (config->interactive) {
                    iRenderer->showInvalidSelect(SelectType::BOT_LEVEL_UI, static_cast<int>(gameSetup.levels[1]));
                }
            }
        } while (!isSelected);

        if (config->interactive) {
            iRenderer->showValidSelect(SelectType::BOT_LEVEL_UI, static_cast<int>(gameSetup.levels[1]));
        }
        Logger::log(std::format("user input 'bot level' = {}", botToString(static_cast<int>(gameSetup.levels[1]))),
                    Logger::Level::DEBUG);
    }

    if (gameSetup.mode == GameMode::EVE) {
        // Context 100+slot*10+level carries both bot index and highlighted level for SDL; Terminal decodes the slot too.
        do {
            if (config->interactive) {
                iRenderer->showSelectMenu(SelectType::MUL_BOT_LEVEL_UI, 101);
            }
            isSelected = iInteraction->selectBotLevel(
                gameSetup.levels,
                0,
                [&](int value) {
                    iRenderer->showSelectMenu(SelectType::MUL_BOT_LEVEL_UI, 100 + value);
                });

            if (!isSelected) {
                abortIfEof("bot 1 level");
                if (config->interactive) {
                    iRenderer->showInvalidSelect(SelectType::MUL_BOT_LEVEL_UI, static_cast<int>(gameSetup.levels[0]));
                }
            }
        } while (!isSelected);

        if (config->interactive) {
            iRenderer->showValidSelect(SelectType::MUL_BOT_LEVEL_UI, static_cast<int>(gameSetup.levels[0]));
        }
        Logger::log(std::format("user input 'bot level[0]' = {}", botToString(static_cast<int>(gameSetup.levels[0]))),
                    Logger::Level::DEBUG);

        do {
            if (config->interactive) {
                iRenderer->showSelectMenu(SelectType::MUL_BOT_LEVEL_UI, 111);
            }
            isSelected = iInteraction->selectBotLevel(
                gameSetup.levels,
                1,
                [&](int value) {
                    iRenderer->showSelectMenu(SelectType::MUL_BOT_LEVEL_UI, 110 + value);
                });

            if (!isSelected) {
                abortIfEof("bot 2 level");
                if (config->interactive) {
                    iRenderer->showInvalidSelect(SelectType::MUL_BOT_LEVEL_UI, static_cast<int>(gameSetup.levels[1]));
                }
            }
        } while (!isSelected);

        if (config->interactive) {
            iRenderer->showValidSelect(SelectType::MUL_BOT_LEVEL_UI, static_cast<int>(gameSetup.levels[1]));
        }
        Logger::log(std::format("user input 'bot level[1]' = {}", botToString(static_cast<int>(gameSetup.levels[1]))),
                    Logger::Level::DEBUG);
    }

    Logic::initBoard(gameSetup.board, gameSetup.size);
    Logger::log("Board initialized!");
    Logger::log("[Engine] Game started!");
}

GameResult Engine::playGame() {
    Logger::log("[Engine] Playing game . . .");

    GameResult gameResult = GameResult(DRAW_RESULT, false, 0);

    if (!sanity_check()) {
        Logger::log("[Engine] Game stopped!", Logger::Level::ERROR);
        return gameResult;
    }

    const bool usesStdin = !config->gui_flag || config->judge_mode;
    const char symbols[2] = {'X', 'O'};
    bool is_bot[2] = {
        gameSetup.mode == GameMode::EVE,
        gameSetup.mode != GameMode::PVP,
    };

    auto makeBotChecked = [](BotLevel level, char sym) -> std::unique_ptr<Bot> {
        Bot* raw = BotFactory::createBot(level, sym);
        if (!raw) {
            Logger::log(std::format("[Engine] Failed to create bot for level {}", static_cast<int>(level)),
                        Logger::Level::ERROR);
            throw std::runtime_error("Invalid bot level");
        }
        return std::unique_ptr<Bot>(raw);
    };

    std::vector<std::unique_ptr<Bot>> bots;
    if (gameSetup.mode == GameMode::PVE) {
        bots.emplace_back(nullptr);
        bots.emplace_back(makeBotChecked(gameSetup.levels[1], symbols[1]));
    } else if (gameSetup.mode == GameMode::EVE) {
        bots.emplace_back(makeBotChecked(gameSetup.levels[0], symbols[0]));
        bots.emplace_back(makeBotChecked(gameSetup.levels[1], symbols[1]));
    }

    int row = -1;
    int col = -1;
    bool is_running = true;
    int player = 0;  // X moves first

    while (is_running) {
        Logger::log(std::format("[Engine] starting turn #{}", gameResult.turns), Logger::Level::DEBUG);

        if (config->interactive && config->gui_flag) iRenderer->clearScreen();
        if (config->interactive) iRenderer->displayBoard(gameSetup.board, gameSetup.size);

        if (config->interactive) {
            if (config->gui_flag) {
                iRenderer->showTurnAnimationFrame(player, is_bot[player], gameSetup.levels[player]);
            } else {
                iRenderer->showPlayer(player, is_bot[player]);
            }
        }

        if (is_bot[player]) {
            if (config->interactive && config->gui_flag) {
                std::uniform_int_distribution<int> botThinkDelay(1500, 2000);
                int delay = botThinkDelay(generator);
                Logger::log(std::format("Bot {} thinking for {}ms", player + 1, delay),
                            Logger::Level::DEBUG);
                auto endTime = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay);
                while (std::chrono::steady_clock::now() < endTime) {
                    iRenderer->showTurnAnimationFrame(player, is_bot[player], gameSetup.levels[player]);
                    iInteraction->pause(16);
                }
            }

            pII point = measureExecutionTime(
                std::format("Bot {} ({}) botMove", player + 1, symbols[player]),
                [&]() {
                    return bots[player]->getMove(
                        gameSetup.board,
                        gameSetup.size,
                        gameSetup.goal,
                        gameSetup.rule);
                },
                TIME_ENABLED);

            row = point.first;
            col = point.second;
        } else {
            bool is_valid = false;
            do {
                if (config->interactive) iRenderer->showSelectMenu(SelectType::PLAYER_UI);
                std::function<void()> onIdle;
                if (config->gui_flag) {
                    onIdle = [&]() {
                        iRenderer->showTurnAnimationFrame(player, is_bot[player], gameSetup.levels[player]);
                    };
                }
                bool gotMove = iInteraction->getPlayerMove(&row, &col, onIdle);
                if (!gotMove && usesStdin && (std::cin.eof() || std::cin.fail())) {
                    Logger::log("[Engine] Unexpected EOF while reading player move.",
                                Logger::Level::ERROR);
                    throw std::runtime_error("Unexpected EOF while reading player move");
                }
                is_valid = gotMove && Logic::isValidMove(gameSetup.board, gameSetup.size, row, col);

                if (!is_valid && config->interactive) {
                    iRenderer->showInvalidMove();
                }
            } while (!is_valid);
        }

        Logic::makeMove(gameSetup.board, row, col, symbols[player]);
        if (config->interactive) {
            iRenderer->showMove(row, col, player, is_bot[player], gameSetup.levels[player]);
        }
        gameResult.turns += 1;

        Logger::log(std::format("player {} make move to ({}, {})", player + 1, row, col),
                    Logger::Level::DEBUG);

        if (Logic::checkWin(gameSetup.board, gameSetup.size, symbols[player], gameSetup.goal, gameSetup.rule)) {
            gameResult.winner = player;
            gameResult.isBot = is_bot[player];
            is_running = false;
        } else if (Logic::checkDraw(gameSetup.board, gameSetup.size)) {
            gameResult.winner = DRAW_RESULT;
            gameResult.isBot = false;
            is_running = false;
        }

        player = (player + 1) % 2;
        Logger::log("[Engine] turn done!", Logger::Level::DEBUG);
    }

    Logger::log("[Engine] Game done!");
    Logger::log("GameEngine playing done!");

    return gameResult;
}

void Engine::endGame(const GameResult& gameResult) {
    Logger::log("[Engine] Ending game . . .");

    if (!sanity_check()) {
        Logger::log("[Engine] Game stopped!", Logger::Level::ERROR);
        return;
    }

    if (config->interactive) {
        iRenderer->clearScreen();
        iRenderer->displayBoard(gameSetup.board, gameSetup.size);

        char symbol = (gameResult.winner == 0) ? 'X' : 'O';
        auto winLine = Logic::getWinLine(gameSetup.board, gameSetup.size, symbol, gameSetup.goal, gameSetup.rule);

        if (winLine) {
            std::string s = "[WinLine] cells: ";
            for (auto [r, c] : winLine->cells) {
                s += std::format("({}, {}) ", r, c);
            }
            Logger::log(s, Logger::Level::DEBUG);
        } else {
            Logger::log("[WinLine] none", Logger::Level::DEBUG);
        }

        iRenderer->showResult(gameResult.winner, gameResult.isBot, winLine ? &(*winLine) : nullptr);

        if (!config->gui_flag) {
            iInteraction->pause();
        }
    } else if (config->judge_mode) {
        iRenderer->printResult(gameResult);
    }

    Logger::log(std::format("after {} turns", gameResult.turns), Logger::Level::DEBUG);

    std::stringstream ss;
    ss << "game end with result: ";
    if (gameResult.winner == DRAW_RESULT) {
        ss << "draw";
    } else {
        ss << "player " << gameResult.winner + 1
           << " (" << (gameResult.isBot ? "bot" : "human") << ") win!";
    }
    Logger::log(ss.str(), Logger::Level::DEBUG);

    ss.str("");
    ss.clear();
    ss << "Game finished after " << gameResult.turns << " turns. Result: ";
    if (gameResult.winner == DRAW_RESULT) {
        ss << "Draw";
    } else {
        ss << "Player " << gameResult.winner + 1
           << " (" << (gameResult.isBot ? "Bot" : "Human") << ")";
    }
    Logger::log(ss.str(), Logger::Level::INFO);

    Logger::log("[Engine] Game ended!");
    Logger::log("GameEngine show endgame done!");
}

void Engine::close() {
    Logger::log("Engine closing . . .");

    iRenderer->close();
    iInteraction->close();

    Logger::log("Engine closed!");
}
