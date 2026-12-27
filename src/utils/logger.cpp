/**
 * Logger cpp implementation
 */
#include "logger.h"

#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "config.h"

namespace Logger {
namespace {

std::ofstream log_file;
bool write_to_file = false;
bool is_judge_mode = false;
bool initialized = false;
Level min_level = Level::INFO;
std::string active_log_path = "log.txt";

const std::string RESET = "\033[0m";
const std::string RED = "\033[31m";
const std::string GREEN = "\033[32m";
const std::string YELLOW = "\033[33m";
const std::string BLUE = "\033[34m";

bool hasFileSink() {
    return write_to_file && log_file.is_open();
}

bool shouldLog(Level level) {
    if (level == Level::MSG) {
        return true;
    }
    return static_cast<int>(level) >= static_cast<int>(min_level);
}

std::tm toLocalTime(std::chrono::system_clock::time_point point) {
    std::time_t raw_time = std::chrono::system_clock::to_time_t(point);
    std::tm local_time{};

    if (std::tm* tm_ptr = std::localtime(&raw_time)) {
        local_time = *tm_ptr;
    }

    return local_time;
}

std::string timestamp(std::chrono::system_clock::time_point point) {
    auto local_time = toLocalTime(point);
    auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(
                      point.time_since_epoch()) %
                  1000;

    std::stringstream ss;
    ss << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S")
       << "." << std::setw(3) << std::setfill('0') << millis.count();
    return ss.str();
}

std::string sinkDescription() {
    if (hasFileSink()) {
        return "file(" + active_log_path + ")";
    }

    return is_judge_mode ? "disabled(judge-mode)" : "console";
}

std::string timerLabel(const std::string& label) {
    if (label.empty()) {
        return "<anonymous>()";
    }

    if (label.size() >= 2 && label.substr(label.size() - 2) == "()") {
        return label;
    }

    return label + "()";
}

std::string capitalizeLogLine(std::string line) {
    size_t pos = 0;

    while (pos < line.size()) {
        while (pos < line.size() &&
               (line[pos] == ' ' || line[pos] == '\t' || line[pos] == '-' || line[pos] == ':')) {
            ++pos;
        }

        if (pos < line.size() && line[pos] == '[') {
            size_t close = line.find(']', pos);
            if (close != std::string::npos) {
                pos = close + 1;
                continue;
            }
        }

        break;
    }

    if (pos < line.size()) {
        unsigned char ch = static_cast<unsigned char>(line[pos]);
        line[pos] = static_cast<char>(std::toupper(ch));
    }

    return line;
}

void writeRaw(const std::string& text) {
    if (hasFileSink()) {
        log_file << text << std::endl;
        log_file.flush();
        return;
    }

    if (!is_judge_mode) {
        std::cout << text << std::endl;
    }
}

std::string formatLine(Level level, const std::string& line) {
    std::stringstream ss;
    std::string normalizedLine = capitalizeLogLine(line);

    if (level != Level::MSG) {
        ss << "[" << levelToString(level) << "] - ";
    }

    auto local_time = toLocalTime(std::chrono::system_clock::now());
    ss << "[" << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S") << "] "
       << normalizedLine;
    return ss.str();
}

void writeFormattedLine(Level level, const std::string& line) {
    std::string formatted = formatLine(level, line);

    if (hasFileSink()) {
        log_file << formatted << std::endl;
        log_file.flush();
        return;
    }

    if (is_judge_mode) {
        return;
    }

    std::ostream& out = (level == Level::ERROR || level == Level::WARNING)
                            ? std::cerr
                            : std::cout;
    out << getColor(level) << formatted << RESET << std::endl;
}

void writeLogMessage(const std::string& msg, Level level) {
    std::stringstream input(msg);
    std::string line;

    while (std::getline(input, line)) {
        writeFormattedLine(level, line);
    }

    if (!msg.empty() && msg.back() == '\n') {
        writeFormattedLine(level, "");
    }
}

std::string buildHeader(bool judge_mode, bool verbose_flag) {
    std::stringstream ss;
    ss << "Tic-tac-toe Game (Version: " << VERSION << " by WenBai (wbai))\n"
       << "Logger: Level-2 developer logger\n"
       << "Mode: " << (judge_mode ? "judge" : "interactive") << "\n"
       << "Min level: " << levelToString(verbose_flag ? Level::DEBUG : Level::INFO) << "\n"
       << "Sink: " << sinkDescription() << "\n"
       << "Started: " << timestamp(std::chrono::system_clock::now()) << "\n"
       << std::string(56, '-');
    return ss.str();
}

}  // namespace

std::string levelToString(Level level) {
    switch (level) {
        case Level::DEBUG:
            return "DEBUG";
        case Level::INFO:
            return "INFO";
        case Level::WARNING:
            return "WARN";
        case Level::ERROR:
            return "ERROR";
        case Level::MSG:
            return "";
        default:
            return "UNKNOWN";
    }
}

std::string getColor(Level level) {
    switch (level) {
        case Level::DEBUG:
            return BLUE;
        case Level::INFO:
            return GREEN;
        case Level::WARNING:
            return YELLOW;
        case Level::ERROR:
            return RED;
        default:
            return RESET;
    }
}

void init(bool judge_mode, bool to_file, const std::string& path, bool verbose_flag) {
    if (log_file.is_open()) {
        log_file.close();
    }

    is_judge_mode = judge_mode;
    write_to_file = to_file && !path.empty();
    active_log_path = path.empty() ? "console" : path;
    min_level = verbose_flag ? Level::DEBUG : Level::INFO;
    initialized = true;

    if (write_to_file) {
        log_file.open(path, std::ios::out | std::ios::trunc);

        if (!log_file.is_open()) {
            std::cerr << "[Logger] Cannot open log file: " << path
                      << ". Falling back to console only." << std::endl;
            write_to_file = false;
        }
    }

    writeRaw(buildHeader(judge_mode, verbose_flag));
}

void log(const std::string& msg, Level level) {
    if (!initialized) {
        initialized = true;
    }

    if (!shouldLog(level)) {
        return;
    }

    writeLogMessage(msg, level);
}

void logExecutionTime(const std::string& label, double seconds, Level level) {
    std::stringstream msg;
    msg << "Execution time of "
        << "[" << timerLabel(label) << "]"
        << " = " << seconds << "s";

    log(msg.str(), level);
}

void flush() {
    if (log_file.is_open()) {
        log_file.flush();
    }

    if (!is_judge_mode) {
        std::cout.flush();
        std::cerr.flush();
    }
}

void close() {
    if (!initialized && !log_file.is_open()) {
        return;
    }

    flush();

    if (log_file.is_open()) {
        log_file.close();
    }

    initialized = false;
    write_to_file = false;
}

}  // namespace Logger
