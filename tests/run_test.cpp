#include <array>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstdint>
#include <string>

#include "fake_clock.hpp"
#include "trysac/micro_bench/microbench.hpp"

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

microbench::Options fake_options() {
  microbench::Options options;
  options.min_sample_time = std::chrono::nanoseconds{1000};
  options.samples = 7;
  options.bootstrap_resamples = 50;
  return options;
}

}  // namespace

TEST_CASE("run with a fake clock reports exact statistics", "[run]") {
  FakeClock::reset();
  int calls = 0;
  const auto result = microbench::run<FakeClock>(
      "name",
      [&calls] {
        ++calls;
        FakeClock::advance(100);
      },
      fake_options());
  CHECK(result.name == "name");
  CHECK(result.median_ns == 100.0);
  CHECK(result.mad_ns == 0.0);
  CHECK(result.ci_low_ns == 100.0);
  CHECK(result.ci_high_ns == 100.0);
  CHECK(result.samples == 7);
  CHECK(result.iterations == 16);
  // Calibration calls the function 1 + 2 + 4 + 8 + 16 times, then 7 samples of 16 calls.
  CHECK(calls == 31 + (7 * 16));
}

TEST_CASE("calibration stops at max_iterations when the sample never gets long enough", "[run]") {
  FakeClock::reset();
  auto options = fake_options();
  options.max_iterations = 5;
  const auto result = microbench::run<FakeClock>("idle", [] {}, options);
  CHECK(result.iterations == 5);
  CHECK(result.median_ns == 0.0);
}

TEST_CASE("a clock that goes backwards is treated as zero elapsed time", "[run]") {
  FakeClock::reset();
  auto options = fake_options();
  options.max_iterations = 4;
  const auto result = microbench::run<FakeClock>("backwards", [] { FakeClock::advance(-100); }, options);
  CHECK(result.iterations == 4);
  CHECK(result.median_ns == 0.0);
  CHECK(result.ci_high_ns == 0.0);
}

TEST_CASE("two runs over the same samples give the same interval", "[run]") {
  const auto once = [] {
    FakeClock::reset();
    int n = 0;
    return microbench::run<FakeClock>("noisy", [&n] { FakeClock::advance(100 + ((n++ % 5) * 10)); }, fake_options());
  };
  const auto first = once();
  const auto second = once();
  CHECK(first.ci_low_ns == second.ci_low_ns);
  CHECK(first.ci_high_ns == second.ci_high_ns);
  CHECK(first.median_ns == second.median_ns);
  CHECK(first.mad_ns == second.mad_ns);
  CHECK(first.ci_low_ns <= first.ci_high_ns);
}

TEST_CASE("run with the default steady clock fills every field", "[run]") {
  microbench::Options options;
  options.samples = 3;
  options.bootstrap_resamples = 20;
  options.min_sample_time = std::chrono::nanoseconds{1000};
  const auto result = microbench::run(
      "steady",
      [] {
        std::uint64_t acc = 0;
        for (std::uint64_t i = 0; i < 100; ++i) {
          acc += i;
        }
        microbench::do_not_optimize(acc);
      },
      options);
  CHECK(result.name == "steady");
  CHECK(result.samples == 3);
  CHECK(result.iterations >= 1);
  CHECK(result.median_ns >= 0.0);
  CHECK(result.mad_ns >= 0.0);
  CHECK(result.ci_low_ns <= result.ci_high_ns);
}

TEST_CASE("run rejects bad names and options", "[run]") {
  FakeClock::reset();
  CHECK(error_code([] { static_cast<void>(microbench::run<FakeClock>("", [] {}, fake_options())); }) == "invalid_name");
  CHECK(error_code([] {
          auto options = fake_options();
          options.samples = 0;
          static_cast<void>(microbench::run<FakeClock>("n", [] {}, options));
        }) == "invalid_option");
}

TEST_CASE("do_not_optimize keeps values intact for any type", "[run]") {
  const int value = 42;
  microbench::do_not_optimize(value);
  CHECK(value == 42);
  std::string text = "abc";
  microbench::do_not_optimize(text);
  CHECK(text == "abc");
  const std::array<int, 64> big{};
  microbench::do_not_optimize(big);
  microbench::do_not_optimize(1 + 2);
  std::uint64_t sum = 0;
  for (std::uint64_t i = 0; i < 1000; ++i) {
    sum += i;
    microbench::do_not_optimize(sum);
  }
  CHECK(sum == 499500);
}

TEST_CASE("the library is reachable under the repository namespace", "[run]") {
  CHECK(trysac::micro_bench::median({1, 2, 3, 4}) == 2.5);
}
