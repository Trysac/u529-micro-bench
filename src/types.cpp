#include "trysac/micro_bench/types.hpp"

#include <chrono>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

namespace microbench {

Error::Error(std::string code, const std::string& message) : std::invalid_argument(message), code_(std::move(code)) {}

const std::string& Error::code() const noexcept { return code_; }

void validate_name(std::string_view name) {
  if (name.empty()) {
    throw Error("invalid_name", "benchmark name must not be empty");
  }
  if (name.size() > kMaxNameLength) {
    throw Error("invalid_name", "benchmark name is too long");
  }
}

void validate_options(const Options& options) {
  if (options.samples == 0 || options.samples > kMaxSamples) {
    throw Error("invalid_option", "samples must be between 1 and 10000");
  }
  if (options.bootstrap_resamples == 0 || options.bootstrap_resamples > kMaxResamples) {
    throw Error("invalid_option", "bootstrap_resamples must be between 1 and 100000");
  }
  if (std::isnan(options.confidence) || options.confidence <= 0.0 || options.confidence >= 1.0) {
    throw Error("invalid_option", "confidence must be between 0 and 1, exclusive");
  }
  if (options.min_sample_time <= std::chrono::nanoseconds::zero() || options.min_sample_time > kMaxSampleTime) {
    throw Error("invalid_option", "min_sample_time must be between 1 ns and 60 s");
  }
  if (options.max_iterations == 0 || options.max_iterations > kMaxIterations) {
    throw Error("invalid_option", "max_iterations must be between 1 and 2^40");
  }
}

}  // namespace microbench
