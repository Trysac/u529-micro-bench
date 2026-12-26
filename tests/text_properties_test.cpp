#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators_all.hpp>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "trysac/micro_bench/microbench.hpp"

namespace {

double naive_median(std::vector<double> v) {
  std::ranges::sort(v);
  const auto n = v.size();
  return n % 2 == 1 ? v.at(n / 2) : (v.at((n / 2) - 1) + v.at(n / 2)) / 2.0;
}

double naive_mad(const std::vector<double>& v) {
  const double center = naive_median(v);
  std::vector<double> deviations;
  deviations.reserve(v.size());
  for (const double x : v) {
    deviations.push_back(std::fabs(x - center));
  }
  return naive_median(deviations);
}

}  // namespace

TEST_CASE("median and mad agree with the obvious implementation", "[properties]") {
  const auto n =
      GENERATE(std::size_t{1}, std::size_t{2}, std::size_t{3}, std::size_t{4}, std::size_t{9}, std::size_t{10});
  const auto values = GENERATE_COPY(take(15, chunk(n, random(-1000.0, 1000.0))));
  CHECK(microbench::median(values) == Catch::Approx(naive_median(values)).margin(1e-9));
  CHECK(microbench::mad(values) == Catch::Approx(naive_mad(values)).margin(1e-9));
  const auto [low, high] = std::ranges::minmax_element(values);
  CHECK(microbench::median(values) >= *low);
  CHECK(microbench::median(values) <= *high);
  CHECK(microbench::mad(values) >= 0.0);
}

TEST_CASE("median ignores order, scales and shifts", "[properties]") {
  const auto values = GENERATE(take(20, chunk(7, random(0.0, 500.0))));
  const std::vector<double> reversed(values.rbegin(), values.rend());
  CHECK(microbench::median(reversed) == microbench::median(values));
  std::vector<double> scaled;
  std::vector<double> shifted;
  for (const double v : values) {
    scaled.push_back(v * 4.0);
    shifted.push_back(v + 100.0);
  }
  CHECK(microbench::median(scaled) == Catch::Approx(microbench::median(values) * 4.0).margin(1e-9));
  CHECK(microbench::mad(shifted) == Catch::Approx(microbench::mad(values)).margin(1e-9));
}

TEST_CASE("the bootstrap interval is ordered, inside the data range and repeatable", "[properties]") {
  const auto values = GENERATE(take(20, chunk(8, random(1.0, 900.0))));
  const auto interval = microbench::bootstrap_interval(values, 200, 0.95, 11);
  const auto again = microbench::bootstrap_interval(values, 200, 0.95, 11);
  const auto [low, high] = std::ranges::minmax_element(values);
  CHECK(interval.low <= interval.high);
  CHECK(interval.low >= *low);
  CHECK(interval.high <= *high);
  CHECK(interval.low == again.low);
  CHECK(interval.high == again.high);
}

TEST_CASE("compare is inconclusive for overlapping intervals and antisymmetric otherwise", "[properties]") {
  const auto v = GENERATE(take(60, chunk(4, random(0.0, 100.0))));
  const microbench::Result a{
      .name = "a",
      .median_ns = 0.0,
      .mad_ns = 0.0,
      .ci_low_ns = v.at(0),
      .ci_high_ns = v.at(0) + v.at(1),
      .samples = 3,
      .iterations = 1,
  };
  const microbench::Result b{
      .name = "b",
      .median_ns = 0.0,
      .mad_ns = 0.0,
      .ci_low_ns = v.at(2),
      .ci_high_ns = v.at(2) + v.at(3),
      .samples = 3,
      .iterations = 1,
  };
  const bool overlap = a.ci_high_ns >= b.ci_low_ns && b.ci_high_ns >= a.ci_low_ns;
  const auto forward = microbench::compare(a, b);
  const auto backward = microbench::compare(b, a);
  if (overlap) {
    CHECK(forward == microbench::Verdict::inconclusive);
    CHECK(backward == microbench::Verdict::inconclusive);
  } else {
    CHECK(forward != microbench::Verdict::inconclusive);
    CHECK((forward == microbench::Verdict::faster) == (backward == microbench::Verdict::slower));
  }
}

TEST_CASE("to_json round-trips the median and keeps the field order", "[properties]") {
  const double value = GENERATE(take(30, random(0.001, 1.0e6)));
  const microbench::Result result{
      .name = "p",
      .median_ns = value,
      .mad_ns = value / 2.0,
      .ci_low_ns = value - 0.0005,
      .ci_high_ns = value + 1.0,
      .samples = 3,
      .iterations = 7,
  };
  const auto json = microbench::to_json(result);
  const std::string head = "\"median_ns\":";
  const auto start = json.find(head) + head.size();
  const auto stop = json.find(",\"mad_ns\"");
  REQUIRE(stop != std::string::npos);
  CHECK(std::stod(json.substr(start, stop - start)) == value);
  std::size_t at = 0;
  for (const char* field : {
           "\"name\"",
           "\"median_ns\"",
           "\"mad_ns\"",
           "\"ci_low_ns\"",
           "\"ci_high_ns\"",
           "\"samples\"",
           "\"iterations\"",
       }) {
    const auto pos = json.find(field, at);
    REQUIRE(pos != std::string::npos);
    at = pos + 1;
  }
}
