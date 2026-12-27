/**
 * Logger header file
 */
#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace Logger {

enum class Level {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    MSG,
};

std::string levelToString(Level level);
std::string getColor(Level level);

void init(bool judge_mode, bool to_file = true, const std::string& path = "log.txt", bool verbose_flag = false);
void log(const std::string& msg, Level level = Level::INFO);
void logExecutionTime(const std::string& label, double seconds, Level level = Level::DEBUG);
void flush();
void close();

template <typename Function>
auto measureExecutionTime(const std::string& label, Function&& func, bool enabled = true)
    -> std::invoke_result_t<Function&&> {
    using ReturnT = std::invoke_result_t<Function&&>;

    auto start = std::chrono::high_resolution_clock::now();

    if constexpr (std::is_void_v<ReturnT>) {
        std::invoke(std::forward<Function>(func));

        if (enabled) {
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> duration = end - start;
            logExecutionTime(label, duration.count());
        }

        return;
    } else {
        ReturnT result = std::invoke(std::forward<Function>(func));

        if (enabled) {
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> duration = end - start;
            logExecutionTime(label, duration.count());
        }

        return result;
    }
}

}  // namespace Logger
