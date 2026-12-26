#include "trysac/micro_bench/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

namespace microbench {

namespace {

void validate_samples(const std::vector<double>& samples, std::size_t limit) {
  if (samples.empty()) {
    throw Error("empty_samples", "samples must not be empty");
  }
  if (samples.size() > limit) {
    throw Error("input_too_large", "too many samples");
  }
  if (!std::ranges::all_of(samples, [](double v) { return std::isfinite(v); })) {
    throw Error("non_finite_sample", "samples must be finite");
  }
}

/// Median of a non-empty vector; reorders it.
double median_in_place(std::vector<double>& values) {
  const auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
  std::ranges::nth_element(values, middle);
  const double upper = *middle;
  if (values.size() % 2 == 1) {
    return upper;
  }
  const double lower = *std::ranges::max_element(values.begin(), middle);
  return std::midpoint(lower, upper);
}

/// SplitMix64: a tiny generator with the same output on every platform.
class SplitMix64 {
 public:
  explicit SplitMix64(std::uint64_t seed) : state_(seed) {}

  std::uint64_t next() {
    state_ += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = state_;
    z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31U);
  }

  /// A value in [0, bound); the modulo bias is negligible for bounds up to 10000.
  std::size_t below(std::size_t bound) { return static_cast<std::size_t>(next() % bound); }

 private:
  std::uint64_t state_;
};

void check_interval(const Result& result) {
  if (!std::isfinite(result.ci_low_ns) || !std::isfinite(result.ci_high_ns) || result.ci_low_ns > result.ci_high_ns) {
    throw Error("invalid_result", "result interval is not finite or is inverted");
  }
}

}  // namespace

double median(const std::vector<double>& values) {
  validate_samples(values, kMaxStatisticsInput);
  std::vector<double> copy = values;
  return median_in_place(copy);
}

double mad(const std::vector<double>& values) {
  const double center = median(values);
  std::vector<double> deviations;
  deviations.reserve(values.size());
  for (const double v : values) {
    deviations.push_back(std::abs(v - center));
  }
  return median_in_place(deviations);
}

Interval bootstrap_interval(const std::vector<double>& samples, std::size_t resamples, double confidence,
                            std::uint64_t seed) {
  validate_samples(samples, kMaxSamples);
  if (resamples == 0 || resamples > kMaxResamples) {
    throw Error("invalid_option", "resamples must be between 1 and 100000");
  }
  if (std::isnan(confidence) || confidence <= 0.0 || confidence >= 1.0) {
    throw Error("invalid_option", "confidence must be between 0 and 1, exclusive");
  }
  SplitMix64 rng(seed);
  std::vector<double> draw(samples.size());
  std::vector<double> medians;
  medians.reserve(resamples);
  for (std::size_t r = 0; r < resamples; ++r) {
    for (double& slot : draw) {
      slot = samples.at(rng.below(samples.size()));
    }
    medians.push_back(median_in_place(draw));
  }
  std::ranges::sort(medians);
  const double alpha = (1.0 - confidence) / 2.0;
  const auto last = static_cast<double>(resamples - 1);
  const auto low_index = static_cast<std::size_t>(std::floor(alpha * last));
  const auto high_index = std::min(resamples - 1, static_cast<std::size_t>(std::ceil((1.0 - alpha) * last)));
  return Interval{.low = medians.at(low_index), .high = medians.at(high_index)};
}

Verdict compare(const Result& a, const Result& b) {
  check_interval(a);
  check_interval(b);
  if (a.ci_high_ns < b.ci_low_ns) {
    return Verdict::faster;
  }
  if (a.ci_low_ns > b.ci_high_ns) {
    return Verdict::slower;
  }
  return Verdict::inconclusive;
}

}  // namespace microbench
