/// @file
/// @brief A deterministic clock for tests: time only moves when a test advances it.
#pragma once

#include <chrono>
#include <cstdint>
#include <ratio>

/// @brief A fake clock; the benchmarked function advances it.
struct FakeClock {
  /// @brief Tick type.
  using rep = std::int64_t;
  /// @brief Tick period.
  using period = std::nano;
  /// @brief Duration type.
  using duration = std::chrono::nanoseconds;
  /// @brief Time point type.
  using time_point = std::chrono::time_point<FakeClock, std::chrono::nanoseconds>;
  /// @brief The clock never goes backwards by itself.
  static constexpr bool is_steady = true;

  /// @brief The current tick count in nanoseconds.
  /// @return A reference to the counter.
  static std::int64_t& ticks() noexcept {
    static std::int64_t value = 0;
    return value;
  }

  /// @brief The current time.
  /// @return The time point.
  static time_point now() noexcept { return time_point(duration(ticks())); }

  /// @brief Moves the clock.
  /// @param ns Nanoseconds to add (may be negative to simulate a broken clock).
  static void advance(std::int64_t ns) noexcept { ticks() += ns; }

  /// @brief Sets the clock back to zero.
  static void reset() noexcept { ticks() = 0; }
};
