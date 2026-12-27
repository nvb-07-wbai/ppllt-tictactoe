/**
 * Tic-tac-toe Game in C++
 * Level 2.0 (OOP paradigm + optional SDL2 GUI)
 *
 * Course starter base by baluong.87 (v0.5, 23/02/2026)
 */
#include <exception>
#include <iostream>

#include "game/engine.h"
#include "game/interface/i_interaction.h"
#include "game/interface/i_renderer.h"
#include "terminal/interaction.h"
#include "terminal/renderer.h"
#include "utils/config.h"
#include "utils/logger.h"

#ifndef DISABLE_SDL
#include "sdl/interaction.h"
#include "sdl/renderer.h"
#endif

int main(int argc, char* argv[]) {
    RunConfig config = parseArgs(argc, argv);

    if (config.is_help) {
        std::cout << configHelpStr();
        return 0;
    }

    Logger::init(config.judge_mode, config.to_file, config.log_file, config.verbose_flag);
    Logger::log("Logger initialized!");
    Logger::log(config.toString(), Logger::Level::DEBUG);

    I_Renderer* iRenderer = nullptr;
    I_Interaction* iInteraction = nullptr;

    if (!config.gui_flag || config.judge_mode) {
        iRenderer = new TerminalRenderer();
        Logger::log("Terminal Renderer initialized!");
        iInteraction = new TerminalInteraction();
        Logger::log("Terminal Interaction initialized!");
    } else {
#ifndef DISABLE_SDL
        iRenderer = new SDLRenderer();
        Logger::log("SDL Renderer initialized!");
        iInteraction = new SDLInteraction();
        Logger::log("SDL Interaction initialized!");
#else
        std::cerr << "Error: SDL2 GUI support is disabled in this build (compiled with DISABLE_SDL).\n"
                  << "Run without -g/--gui_flag for Terminal mode, or rebuild with -DENABLE_SDL=ON.\n";
        Logger::log("GUI requested (-g/--gui_flag), but SDL2 is disabled in this build.",
                    Logger::Level::ERROR);
        Logger::close();
        return 1;
#endif
    }
    Logger::log("Infra initialized!");

    int exitCode = 0;
    Engine* engine = new Engine(&config, iRenderer, iInteraction);

    try {
        engine->init();
        engine->startGame();
        GameResult gameResult = engine->playGame();
        engine->endGame(gameResult);
    } catch (const QuitException&) {
        Logger::log("Quit signal received. Cleaning up...", Logger::Level::WARNING);
    } catch (const NotImplementedException&) {
        Logger::log("Some functions are not implemented. Cleaning up...", Logger::Level::WARNING);
    } catch (const std::exception& e) {
        Logger::log(std::string("Runtime error: ") + e.what(), Logger::Level::ERROR);
        exitCode = 1;
    }

    engine->close();
    Logger::log("GameInteraction closed!");

    delete engine;
    delete iRenderer;
    delete iInteraction;

    Logger::log("GameLogger closing . . .");
    Logger::close();

    return exitCode;
}
