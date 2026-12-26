#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <stdexcept>
#include <string>

#include "trysac/micro_bench/types.hpp"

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

template <class F>
std::string options_error(F mutate) {
  microbench::Options options;
  mutate(options);
  return error_code([&options] { microbench::validate_options(options); });
}

}  // namespace

TEST_CASE("Error carries a stable code and is an invalid_argument", "[types]") {
  const microbench::Error error("some_code", "some message");
  CHECK(error.code() == "some_code");
  CHECK(std::string(error.what()) == "some message");
  const std::invalid_argument& base = error;
  CHECK(std::string(base.what()) == "some message");
}

TEST_CASE("validate_name accepts normal names and rejects empty or long ones", "[types]") {
  CHECK_NOTHROW(microbench::validate_name("sort"));
  CHECK_NOTHROW(microbench::validate_name(std::string(microbench::kMaxNameLength, 'a')));
  CHECK(error_code([] { microbench::validate_name(""); }) == "invalid_name");
  CHECK(error_code([] { microbench::validate_name(std::string(microbench::kMaxNameLength + 1, 'a')); }) ==
        "invalid_name");
}

TEST_CASE("validate_options accepts the defaults", "[types]") {
  CHECK_NOTHROW(microbench::validate_options(microbench::Options{}));
  CHECK(microbench::Options{}.samples == 30);
  CHECK(microbench::Options{}.seed == microbench::kDefaultSeed);
}

TEST_CASE("validate_options rejects every out-of-range field", "[types]") {
  const std::string bad = "invalid_option";
  CHECK(options_error([](microbench::Options& o) { o.samples = 0; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.samples = microbench::kMaxSamples + 1; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.bootstrap_resamples = 0; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.bootstrap_resamples = microbench::kMaxResamples + 1; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.confidence = 0.0; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.confidence = 1.0; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.confidence = -0.5; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.confidence = std::nan(""); }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.min_sample_time = std::chrono::nanoseconds{0}; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.min_sample_time = microbench::kMaxSampleTime * 2; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.max_iterations = 0; }) == bad);
  CHECK(options_error([](microbench::Options& o) { o.max_iterations = microbench::kMaxIterations + 1; }) == bad);
}
