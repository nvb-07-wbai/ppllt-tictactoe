/**
 * Helper header file
 */
#pragma once

#include <functional>
#include <string>
#include <type_traits>

// Measures execution time of a callable and logs it when enabled.
template <typename Function>
auto measureExecutionTime(const std::string& label, Function&& func, bool enabled)
    -> std::invoke_result_t<Function&&>;

#include "helper.tpp"
