#include <array>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#ifdef __linux__
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <filesystem>
#endif

#include "fake_clock.hpp"
#include "trysac/micro_bench/microbench.hpp"

#ifdef __linux__
extern "C" char** environ;
#endif

namespace {

constexpr std::string_view kMarker = "MICROBENCH_JSON ";
constexpr std::string_view kExpectedJson =
    R"json({"name":"example","median_ns":100,"mad_ns":0,"ci_low_ns":100,"ci_high_ns":100,"samples":5,"iterations":16})json";

#ifdef __linux__

constexpr std::string_view kChildTest = "example program prints its result";

struct ProcessOutput {
  int exit_code{-1};
  std::string text;
};

/// Runs this very test binary as a separate process with one test case selected and captures its stdout.
ProcessOutput run_self(std::string_view test_name) {
  std::string exe = std::filesystem::read_symlink("/proc/self/exe").string();
  std::string seed_flag = "--rng-seed";
  std::string seed_value = "1";
  std::string name{test_name};
  std::vector<char*> argv{exe.data(), seed_flag.data(), seed_value.data(), name.data(), nullptr};

  std::array<int, 2> fds{};
  REQUIRE(pipe(fds.data()) == 0);
  posix_spawn_file_actions_t actions;
  REQUIRE(posix_spawn_file_actions_init(&actions) == 0);
  const int read_fd = fds.at(0);
  const int write_fd = fds.at(1);
  REQUIRE(posix_spawn_file_actions_adddup2(&actions, write_fd, STDOUT_FILENO) == 0);
  REQUIRE(posix_spawn_file_actions_addclose(&actions, read_fd) == 0);
  REQUIRE(posix_spawn_file_actions_addclose(&actions, write_fd) == 0);
  pid_t pid = 0;
  REQUIRE(posix_spawn(&pid, exe.c_str(), &actions, nullptr, argv.data(), environ) == 0);
  posix_spawn_file_actions_destroy(&actions);
  close(write_fd);

  ProcessOutput output;
  std::array<char, 4096> buffer{};
  for (;;) {
    const ssize_t count = read(read_fd, buffer.data(), buffer.size());
    if (count <= 0) {
      break;
    }
    output.text.append(buffer.data(), static_cast<std::size_t>(count));
  }
  close(read_fd);
  int status = 0;
  REQUIRE(waitpid(pid, &status, 0) == pid);
  output.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  return output;
}

std::string find_marker_payload(const std::string& text) {
  const auto pos = text.find(kMarker);
  if (pos == std::string::npos) {
    return {};
  }
  const auto start = pos + kMarker.size();
  const auto end = text.find('\n', start);
  return text.substr(start, end == std::string::npos ? std::string::npos : end - start);
}

#endif

}  // namespace

TEST_CASE("example program prints its result", "[example]") {
  FakeClock::reset();
  microbench::Options options;
  options.min_sample_time = std::chrono::nanoseconds{1000};
  options.samples = 5;
  options.bootstrap_resamples = 100;
  const auto result = microbench::run<FakeClock>("example", [] { FakeClock::advance(100); }, options);
  const auto json = microbench::to_json(result);
  std::cout << kMarker << json << '\n' << std::flush;
  CHECK(json == kExpectedJson);
}

TEST_CASE("the example program runs as a separate process", "[example]") {
#ifdef __linux__
  const auto output = run_self(kChildTest);
  CHECK(output.exit_code == 0);
  const auto json = find_marker_payload(output.text);
  CHECK(json == kExpectedJson);
  const std::array<std::string_view, 7> fields{
      "\"name\"", "\"median_ns\"", "\"mad_ns\"", "\"ci_low_ns\"", "\"ci_high_ns\"", "\"samples\"", "\"iterations\"",
  };
  std::size_t at = 0;
  for (const auto field : fields) {
    const auto pos = json.find(field, at);
    REQUIRE(pos != std::string::npos);
    at = pos + 1;
  }
#else
  SUCCEED("launching a child process is only implemented on Linux");
#endif
}
