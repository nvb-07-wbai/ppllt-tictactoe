/**
 * Helper template implementation
 */
#include "helper.h"

#include <type_traits>
#include <utility>

#include "logger.h"

template <typename Function>
auto measureExecutionTime(const std::string& label, Function&& func, bool enabled)
    -> std::invoke_result_t<Function&&> {
    using ReturnT = std::invoke_result_t<Function&&>;

    if constexpr (std::is_void_v<ReturnT>) {
        Logger::measureExecutionTime(label, std::forward<Function>(func), enabled);
        return;
    } else {
        return Logger::measureExecutionTime(label, std::forward<Function>(func), enabled);
    }
}
