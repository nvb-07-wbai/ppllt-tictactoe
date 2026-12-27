/**
 * Engine header file
 */
#pragma once

#include "../utils/config.h"
#include "interface/i_interaction.h"
#include "interface/i_renderer.h"
#include "setup.h"

class Engine {
   private:
    const RunConfig* config;      // non-owning
    I_Renderer* iRenderer;        // non-owning
    I_Interaction* iInteraction;  // non-owning

    GameSetup gameSetup;

    bool sanity_check();

   public:
    Engine(const RunConfig* _config, I_Renderer* _iRenderer, I_Interaction* _iInteraction);
    ~Engine();

    void init();
    void startGame();
    GameResult playGame();
    void endGame(const GameResult& gameResult);
    void close();
};
