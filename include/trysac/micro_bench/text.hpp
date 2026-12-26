/// @file
/// @brief Text rendering of results: JSON with a fixed field order and verdict names.
#pragma once

#include <string>
#include <string_view>

#include "trysac/micro_bench/types.hpp"

namespace microbench {

/// @brief Renders a result as one line of JSON with the fields in a fixed order: `name`, `median_ns`, `mad_ns`,
/// `ci_low_ns`, `ci_high_ns`, `samples`, `iterations`.
/// @param result The result to render.
/// @return The JSON text, without spaces or a trailing newline.
/// @throws Error `invalid_name` (empty, too long or not valid UTF-8) or `invalid_result` (a non-finite number).
[[nodiscard]] std::string to_json(const Result& result);

/// @brief The name of a verdict: `faster`, `slower` or `inconclusive`.
/// @param verdict The verdict.
/// @return The name.
/// @throws Error `invalid_result` for a value that is not a `Verdict` enumerator.
[[nodiscard]] std::string_view verdict_name(Verdict verdict);

}  // namespace microbench
