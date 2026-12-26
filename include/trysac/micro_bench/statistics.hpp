/// @file
/// @brief Pure statistics: median, MAD, the seeded bootstrap interval and the comparison of two results.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "trysac/micro_bench/types.hpp"

namespace microbench {

/// @brief A closed interval of nanoseconds.
struct Interval {
  /// @brief The lower end.
  double low;
  /// @brief The upper end.
  double high;
};

/// @brief The median of the values; the mean of the two middle values when the count is even.
/// @param values The values; at most `kMaxStatisticsInput`, all finite.
/// @return The median.
/// @throws Error `empty_samples` (message `samples must not be empty`), `input_too_large` or `non_finite_sample`.
[[nodiscard]] double median(const std::vector<double>& values);

/// @brief The median absolute deviation: the median of the distances to the median.
/// @param values The values; at most `kMaxStatisticsInput`, all finite.
/// @return The MAD, not scaled.
/// @throws Error as for `median`.
[[nodiscard]] double mad(const std::vector<double>& values);

/// @brief A percentile bootstrap interval of the median, deterministic for a given seed.
/// @param samples The samples; at most `kMaxSamples`, all finite.
/// @param resamples Number of resamples (1 to `kMaxResamples`).
/// @param confidence Confidence level, strictly between 0 and 1.
/// @param seed Seed of the internal generator.
/// @return The interval.
/// @throws Error `empty_samples`, `input_too_large`, `non_finite_sample` or `invalid_option`.
[[nodiscard]] Interval bootstrap_interval(const std::vector<double>& samples, std::size_t resamples = 1000,
                                          double confidence = 0.95, std::uint64_t seed = kDefaultSeed);

/// @brief Compares the first result with the second using their bootstrap intervals.
/// @param a The first result.
/// @param b The second result.
/// @return `Verdict::faster` or `Verdict::slower` only when the intervals are disjoint, otherwise
/// `Verdict::inconclusive` (overlapping or touching intervals).
/// @throws Error `invalid_result` when an interval is not finite or is inverted.
[[nodiscard]] Verdict compare(const Result& a, const Result& b);

}  // namespace microbench
