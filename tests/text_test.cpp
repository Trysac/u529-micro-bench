#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <limits>
#include <string>

#include "trysac/micro_bench/text.hpp"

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

std::string bytes(std::initializer_list<int> values) {
  std::string out;
  for (const int value : values) {
    out.push_back(static_cast<char>(value));
  }
  return out;
}

microbench::Result named(const std::string& name) {
  return microbench::Result{
      .name = name,
      .median_ns = 100.0,
      .mad_ns = 0.0,
      .ci_low_ns = 100.0,
      .ci_high_ns = 100.0,
      .samples = 5,
      .iterations = 16,
  };
}

}  // namespace

TEST_CASE("to_json writes the fields in a fixed order", "[text]") {
  const microbench::Result result{
      .name = "example",
      .median_ns = 100.0,
      .mad_ns = 0.0,
      .ci_low_ns = 100.0,
      .ci_high_ns = 100.0,
      .samples = 5,
      .iterations = 16,
  };
  CHECK(
      microbench::to_json(result) ==
      R"json({"name":"example","median_ns":100,"mad_ns":0,"ci_low_ns":100,"ci_high_ns":100,"samples":5,"iterations":16})json");
}

TEST_CASE("to_json writes fractional numbers", "[text]") {
  const microbench::Result result{
      .name = "frac",
      .median_ns = 2.5,
      .mad_ns = 0.25,
      .ci_low_ns = 2.0,
      .ci_high_ns = 3.0,
      .samples = 4,
      .iterations = 1,
  };
  CHECK(
      microbench::to_json(result) ==
      R"json({"name":"frac","median_ns":2.5,"mad_ns":0.25,"ci_low_ns":2,"ci_high_ns":3,"samples":4,"iterations":1})json");
}

TEST_CASE("to_json escapes quotes, backslashes and control characters", "[text]") {
  const auto name = bytes({'a', 0x22, 'b', 0x5C, 'c', 0x0A, 0x0D, 0x09, 0x08, 0x0C, 0x01, 0x1F});
  const auto json = microbench::to_json(named(name));
  CHECK(json.starts_with(R"json({"name":"a\"b\\c\n\r\t\b\f\u0001\u001f","median_ns")json"));
}

TEST_CASE("to_json passes valid UTF-8 through", "[text]") {
  const auto name = bytes({0xC3, 0xA9, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x98, 0x80});
  CHECK(microbench::to_json(named(name)).starts_with("{\"name\":\"" + name + "\","));
}

TEST_CASE("to_json rejects invalid UTF-8", "[text]") {
  const std::string expected = "invalid_name";
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xC3, 0x28})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xC0, 0x80})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xED, 0xA0, 0x80})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xE2, 0x82})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xF5, 0x80, 0x80, 0x80})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xF4, 0x90, 0x80, 0x80})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0x80})))); }) == expected);
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(bytes({0xE2, 0x28, 0xA1})))); }) == expected);
}

TEST_CASE("to_json rejects bad names and non-finite numbers", "[text]") {
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(""))); }) == "invalid_name");
  CHECK(error_code([] { static_cast<void>(microbench::to_json(named(std::string(300, 'a')))); }) == "invalid_name");
  auto result = named("n");
  result.median_ns = std::numeric_limits<double>::quiet_NaN();
  CHECK(error_code([&] { static_cast<void>(microbench::to_json(result)); }) == "invalid_result");
  result.median_ns = 1.0;
  result.ci_high_ns = std::numeric_limits<double>::infinity();
  CHECK(error_code([&] { static_cast<void>(microbench::to_json(result)); }) == "invalid_result");
}

TEST_CASE("verdict_name gives the three names", "[text]") {
  CHECK(microbench::verdict_name(microbench::Verdict::faster) == "faster");
  CHECK(microbench::verdict_name(microbench::Verdict::slower) == "slower");
  CHECK(microbench::verdict_name(microbench::Verdict::inconclusive) == "inconclusive");
  CHECK(error_code([] { static_cast<void>(microbench::verdict_name(static_cast<microbench::Verdict>(99))); }) ==
        "invalid_result");
}
