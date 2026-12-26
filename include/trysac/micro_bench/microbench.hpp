/// @file
/// @brief The micro-benchmark harness: `run`, `do_not_optimize` and the umbrella include of the library.
#pragma once

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "trysac/micro_bench/statistics.hpp"
#include "trysac/micro_bench/text.hpp"
#include "trysac/micro_bench/types.hpp"

namespace microbench {

/// @brief A clock usable by `run`: it has a `time_point` and a static `now()` returning it.
template <class C>
concept BenchmarkClock = requires {
  typename C::time_point;
  { C::now() } -> std::same_as<typename C::time_point>;
};

/// @brief Makes the optimizer assume that `value` is read, so the computation producing it is kept.
/// @tparam T Any type.
/// @param value The value to keep alive.
template <class T>
void do_not_optimize(const T& value) {
#if defined(__GNUC__) || defined(__clang__)
  // An empty asm statement is the only way to make the optimizer assume a read without emitting one.
  // NOLINTNEXTLINE(portability-no-assembler): the other branch is the portable fallback.
  __asm__ __volatile__("" : : "g"(std::addressof(value)) : "memory");
#else
  static_cast<void>(
      *static_cast<const volatile unsigned char*>(static_cast<const volatile void*>(std::addressof(value))));
#endif
}

/// @brief Calibrates, samples and summarizes a function.
///
/// Calibration starts at one iteration and doubles it until one sample lasts at least `options.min_sample_time`
/// (or `options.max_iterations` is reached). Then `options.samples` samples of that many calls are timed.
///
/// @tparam Clock The clock; defaults to `std::chrono::steady_clock`. Tests inject a fake clock.
/// @tparam Fn A callable taking no arguments.
/// @param name The benchmark name (1 to `kMaxNameLength` bytes).
/// @param fn The function to measure, taken by value; pass `std::ref(fn)` to measure one that must not be copied.
/// @param options The run settings.
/// @return The statistics, in nanoseconds per call.
/// @throws Error `invalid_name` or `invalid_option` for bad arguments.
template <BenchmarkClock Clock = std::chrono::steady_clock, class Fn>
[[nodiscard]] Result run(std::string_view name, Fn fn, const Options& options = Options{})
  requires std::invocable<Fn&>
{
  validate_name(name);
  validate_options(options);

  const auto time_batch = [&fn](std::uint64_t count) {
    const auto start = Clock::now();
    for (std::uint64_t i = 0; i < count; ++i) {
      fn();
    }
    const auto stop = Clock::now();
    // A clock that goes backwards is treated as zero elapsed time.
    return std::max(0.0, std::chrono::duration<double, std::nano>(stop - start).count());
  };

  const double target = std::chrono::duration<double, std::nano>(options.min_sample_time).count();
  std::uint64_t iterations = 1;
  while (iterations < options.max_iterations && time_batch(iterations) < target) {
    iterations = std::min(iterations * 2, options.max_iterations);
  }

  std::vector<double> per_call;
  per_call.reserve(options.samples);
  for (std::size_t i = 0; i < options.samples; ++i) {
    per_call.push_back(time_batch(iterations) / static_cast<double>(iterations));
  }

  const Interval interval = bootstrap_interval(per_call, options.bootstrap_resamples, options.confidence, options.seed);
  return Result{
      .name = std::string(name),
      .median_ns = median(per_call),
      .mad_ns = mad(per_call),
      .ci_low_ns = interval.low,
      .ci_high_ns = interval.high,
      .samples = per_call.size(),
      .iterations = iterations,
  };
}

}  // namespace microbench

/// @brief The library namespace under the repository identity.
namespace trysac {
/// @brief Alias of `microbench`.
namespace micro_bench = ::microbench;
}  // namespace trysac
