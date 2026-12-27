/**
 * Config header file
 */
#pragma once

#include <ostream>
#include <string>

#include "../game/setup.h"

inline const std::string VERSION = "0.4.0";

struct RunConfig {
    // Core
    bool interactive = true;
    bool judge_mode = false;
    std::string input_file;

    bool to_file = true;
    std::string log_file = "log.txt";

    bool verbose_flag = false;
    bool gui_flag = false;

    bool is_help = false;

    // Display settings (used by SDL GUI)
    int screenWidth = 1280;
    int screenHeight = 720;
    int boardPadding = 90;

    friend std::ostream& operator<<(std::ostream& os, const RunConfig& config);
    std::string toString() const;
};

RunConfig parseArgs(int argc, char* argv[]);
std::string configHelpStr();
