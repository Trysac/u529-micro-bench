#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "trysac/micro_bench/statistics.hpp"

namespace {

template <class F>
std::string error_code(F f) {
  try {
    f();
  } catch (const microbench::Error& e) {
    return e.code();
  }
  return {};
}

microbench::Result interval_result(double low, double high) {
  return microbench::Result{
      .name = "x",
      .median_ns = (low + high) / 2.0,
      .mad_ns = 0.0,
      .ci_low_ns = low,
      .ci_high_ns = high,
      .samples = 3,
      .iterations = 1,
  };
}

}  // namespace

TEST_CASE("median examples", "[statistics]") {
  CHECK(microbench::median({1, 2, 3, 4, 100}) == 3.0);
  CHECK(microbench::median({1, 2, 3, 4}) == 2.5);
  CHECK(microbench::median({7}) == 7.0);
  CHECK(microbench::median({5, 1, 4, 2, 3}) == 3.0);
  CHECK(microbench::median({2, 2}) == 2.0);
}

TEST_CASE("mad examples", "[statistics]") {
  CHECK(microbench::mad({1, 2, 3, 4, 100}) == 1.0);
  CHECK(microbench::mad({5, 5, 5}) == 0.0);
  CHECK(microbench::mad({1, 2, 3, 4}) == 1.0);
}

TEST_CASE("empty samples throw std::invalid_argument with a fixed message", "[statistics]") {
  CHECK_THROWS_MATCHES(static_cast<void>(microbench::median({})), std::invalid_argument,
                       Catch::Matchers::Message("samples must not be empty"));
  CHECK_THROWS_MATCHES(static_cast<void>(microbench::mad({})), std::invalid_argument,
                       Catch::Matchers::Message("samples must not be empty"));
  CHECK_THROWS_MATCHES(static_cast<void>(microbench::bootstrap_interval({})), std::invalid_argument,
                       Catch::Matchers::Message("samples must not be empty"));
  CHECK(error_code([] { static_cast<void>(microbench::median({})); }) == "empty_samples");
}

TEST_CASE("non-finite and oversized inputs are rejected", "[statistics]") {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  CHECK(error_code([&] { static_cast<void>(microbench::median({1.0, nan})); }) == "non_finite_sample");
  CHECK(error_code([&] { static_cast<void>(microbench::mad({inf, 1.0})); }) == "non_finite_sample");
  const std::vector<double> big(microbench::kMaxStatisticsInput + 1, 1.0);
  CHECK(error_code([&] { static_cast<void>(microbench::median(big)); }) == "input_too_large");
  const std::vector<double> too_many(microbench::kMaxSamples + 1, 1.0);
  CHECK(error_code([&] { static_cast<void>(microbench::bootstrap_interval(too_many)); }) == "input_too_large");
}

TEST_CASE("bootstrap interval is deterministic for a fixed seed", "[statistics]") {
  const std::vector<double> samples{10, 12, 11, 40, 13, 12, 11, 10, 15, 14};
  const auto first = microbench::bootstrap_interval(samples);
  const auto second = microbench::bootstrap_interval(samples);
  CHECK(first.low == second.low);
  CHECK(first.high == second.high);
  CHECK(first.low <= first.high);
  const auto other = microbench::bootstrap_interval(samples, 500, 0.9, 7);
  const auto other_again = microbench::bootstrap_interval(samples, 500, 0.9, 7);
  CHECK(other.low == other_again.low);
  CHECK(other.high == other_again.high);
}

TEST_CASE("bootstrap interval of constant or single samples is a point", "[statistics]") {
  const auto constant = microbench::bootstrap_interval({100, 100, 100, 100});
  CHECK(constant.low == 100.0);
  CHECK(constant.high == 100.0);
  const auto single = microbench::bootstrap_interval({3.5}, 1);
  CHECK(single.low == 3.5);
  CHECK(single.high == 3.5);
}

TEST_CASE("bootstrap interval rejects bad parameters", "[statistics]") {
  const std::vector<double> samples{1, 2, 3};
  CHECK(error_code([&] { static_cast<void>(microbench::bootstrap_interval(samples, 0)); }) == "invalid_option");
  CHECK(error_code([&] {
          static_cast<void>(microbench::bootstrap_interval(samples, microbench::kMaxResamples + 1));
        }) == "invalid_option");
  CHECK(error_code([&] { static_cast<void>(microbench::bootstrap_interval(samples, 10, 0.0)); }) == "invalid_option");
  CHECK(error_code([&] { static_cast<void>(microbench::bootstrap_interval(samples, 10, 1.0)); }) == "invalid_option");
  CHECK(error_code([&] { static_cast<void>(microbench::bootstrap_interval(samples, 10, std::nan(""))); }) ==
        "invalid_option");
}

TEST_CASE("compare says faster, slower or inconclusive", "[statistics]") {
  const auto fast = interval_result(10, 12);
  const auto slow = interval_result(20, 22);
  CHECK(microbench::compare(fast, slow) == microbench::Verdict::faster);
  CHECK(microbench::compare(slow, fast) == microbench::Verdict::slower);
  CHECK(microbench::compare(fast, fast) == microbench::Verdict::inconclusive);
}

TEST_CASE("compare treats touching and overlapping intervals as inconclusive", "[statistics]") {
  CHECK(microbench::compare(interval_result(10, 20), interval_result(20, 30)) == microbench::Verdict::inconclusive);
  CHECK(microbench::compare(interval_result(20, 30), interval_result(10, 20)) == microbench::Verdict::inconclusive);
  CHECK(microbench::compare(interval_result(10, 25), interval_result(20, 30)) == microbench::Verdict::inconclusive);
  CHECK(microbench::compare(interval_result(10, 40), interval_result(20, 30)) == microbench::Verdict::inconclusive);
}

TEST_CASE("compare rejects invalid intervals", "[statistics]") {
  const auto good = interval_result(1, 2);
  CHECK(error_code([&] { static_cast<void>(microbench::compare(interval_result(5, 1), good)); }) == "invalid_result");
  CHECK(error_code([&] { static_cast<void>(microbench::compare(good, interval_result(5, 1))); }) == "invalid_result");
  CHECK(error_code([&] { static_cast<void>(microbench::compare(good, interval_result(std::nan(""), 1))); }) ==
        "invalid_result");
  CHECK(error_code([&] {
          static_cast<void>(microbench::compare(good, interval_result(1, std::numeric_limits<double>::infinity())));
        }) == "invalid_result");
}
