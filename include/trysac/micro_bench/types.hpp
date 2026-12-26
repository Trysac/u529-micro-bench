/// @file
/// @brief Public types of the micro-benchmark harness: options, result, verdict and the error class.
#pragma once

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

/// @brief The public API of this library.
namespace microbench {

/// @brief Longest accepted benchmark name, in bytes.
inline constexpr std::size_t kMaxNameLength = 256;
/// @brief Largest number of samples one benchmark or one bootstrap may use.
inline constexpr std::size_t kMaxSamples = 10'000;
/// @brief Largest number of bootstrap resamples.
inline constexpr std::size_t kMaxResamples = 100'000;
/// @brief Largest number of values `median` and `mad` accept.
inline constexpr std::size_t kMaxStatisticsInput = 1'000'000;
/// @brief Largest number of iterations per sample.
inline constexpr std::uint64_t kMaxIterations = std::uint64_t{1} << 40U;
/// @brief Longest accepted `min_sample_time`.
inline constexpr std::chrono::nanoseconds kMaxSampleTime{std::chrono::seconds{60}};
/// @brief The default fixed seed of the bootstrap.
inline constexpr std::uint64_t kDefaultSeed = 0x9E3779B97F4A7C15ULL;

/// @brief The single error type of the library; the `code()` is stable and machine readable.
///
/// Codes: `empty_samples`, `non_finite_sample`, `input_too_large`, `invalid_option`, `invalid_name`,
/// `invalid_result`.
class Error : public std::invalid_argument {
 public:
  /// @brief Creates the error.
  /// @param code Stable machine-readable code.
  /// @param message Human-readable message; never contains caller input.
  Error(std::string code, const std::string& message);

  /// @brief The stable machine-readable code.
  /// @return The code given at construction.
  [[nodiscard]] const std::string& code() const noexcept;

 private:
  /// @brief The stored code.
  std::string code_;
};

/// @brief Settings of one benchmark run.
struct Options {
  /// @brief Calibration doubles the iteration count until one sample lasts at least this long.
  std::chrono::nanoseconds min_sample_time{std::chrono::milliseconds{1}};
  /// @brief Number of samples to collect (1 to `kMaxSamples`).
  std::size_t samples{30};
  /// @brief Number of bootstrap resamples (1 to `kMaxResamples`).
  std::size_t bootstrap_resamples{1000};
  /// @brief Confidence level of the bootstrap interval, strictly between 0 and 1.
  double confidence{0.95};
  /// @brief Seed of the bootstrap generator; the same samples and seed give the same interval.
  std::uint64_t seed{kDefaultSeed};
  /// @brief Upper bound of the calibrated iteration count (1 to `kMaxIterations`).
  std::uint64_t max_iterations{std::uint64_t{1} << 30U};
};

/// @brief The statistics of one benchmark; all times are nanoseconds per call of the function.
struct Result {
  /// @brief The benchmark name.
  std::string name;
  /// @brief Median of the per-call sample times.
  double median_ns{0.0};
  /// @brief Median absolute deviation of the per-call sample times.
  double mad_ns{0.0};
  /// @brief Lower end of the bootstrap interval of the median.
  double ci_low_ns{0.0};
  /// @brief Upper end of the bootstrap interval of the median.
  double ci_high_ns{0.0};
  /// @brief Number of samples collected.
  std::size_t samples{0};
  /// @brief Calls of the function per sample, found by calibration.
  std::uint64_t iterations{0};
};

/// @brief The outcome of comparing two results.
enum class Verdict : std::uint8_t {
  /// @brief The first result is proven faster: its interval lies entirely below the other.
  faster,
  /// @brief The first result is proven slower: its interval lies entirely above the other.
  slower,
  /// @brief The intervals overlap, so no difference is proven.
  inconclusive,
};

/// @brief Checks a benchmark name.
/// @param name The name to check.
/// @throws Error with code `invalid_name` when it is empty or longer than `kMaxNameLength`.
void validate_name(std::string_view name);

/// @brief Checks the options of a run.
/// @param options The options to check.
/// @throws Error with code `invalid_option` when a field is out of its documented range.
void validate_options(const Options& options);

}  // namespace microbench
