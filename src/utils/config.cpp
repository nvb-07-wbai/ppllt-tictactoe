/**
 * Config cpp implementation
 */
#include "config.h"

#include <filesystem>
#include <sstream>

namespace {

std::string defaultLogPathBesideExecutable(const char* executable_path) {
    std::filesystem::path exe_path(executable_path ? executable_path : "");
    std::filesystem::path exe_dir = exe_path.parent_path();

    if (exe_dir.empty()) {
        return "log.txt";
    }

    return (exe_dir / "log.txt").string();
}

}  // namespace

RunConfig parseArgs(int argc, char* argv[]) {
    RunConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-j" || arg == "--judge") {
            config.judge_mode = true;
            config.interactive = false;
        } else if ((arg == "-i" || arg == "--input") && i + 1 < argc) {
            config.input_file = argv[++i];
        } else if (arg == "-l" || arg == "--log") {
            if (i + 1 < argc) {
                config.log_file = argv[++i];
            } else {
                config.log_file = "";
            }

            if (config.log_file.empty()) {
                config.to_file = false;
            }
        } else if (arg == "-v" || arg == "--verbose") {
            config.verbose_flag = true;
        } else if (arg == "-g" || arg == "--gui_flag") {
            config.gui_flag = true;
        } else if (arg == "-h" || arg == "--help") {
            config.is_help = true;
        }
    }

    if (config.to_file && config.log_file == "log.txt") {
        config.log_file = defaultLogPathBesideExecutable(argc > 0 ? argv[0] : nullptr);
    }

    return config;
}

std::ostream& operator<<(std::ostream& os, const RunConfig& config) {
    os << std::boolalpha
       << "RunConfig {\n"
       << "  interactive:  " << config.interactive << "\n"
       << "  judge_mode:   " << config.judge_mode << "\n"
       << "  input_file:   \"" << config.input_file << "\"\n"
       << "  to_file:      " << config.to_file << "\n"
       << "  log_file:     \"" << config.log_file << "\"\n"
       << "  verbose_flag: " << config.verbose_flag << "\n"
       << "  gui_flag:     " << config.gui_flag << "\n"
       << "  is_help:      " << config.is_help << "\n"
       << "}";
    return os;
}

std::string RunConfig::toString() const {
    std::stringstream ss;
    ss << *this;
    return ss.str();
}

std::string configHelpStr() {
    std::stringstream ss;
    ss << "Tic-tac-toe Game (Version: " << VERSION << " by baluong.87)\n"
       << "Usage: \n"
       << "\t--judge, -j\tEnable judge mode (no UI, standard output only)\n"
       << "\t--input, -i\tPath to input file\n"
       << "\t--log, -l\tPath to log file (default: beside game.exe/log.txt)\n"
       << "\t--verbose, -v\tEnable verbose flag (logging level to DEBUG)\n"
       << "\t--gui_flag, -g\tEnable GUI flag (play game with GUI)\n"
       << "\t--help, -h\tShow this help message\n";
    return ss.str();
}
