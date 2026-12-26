# Architecture

`micro-bench` is a small C++20 library in namespace `microbench` (alias `trysac::micro_bench`). It measures a function and reports statistics that resist outliers.

## Layout

| File | Role |
|---|---|
| `include/trysac/micro_bench/types.hpp`, `src/types.cpp` | `Options`, `Result`, `Verdict`, the `Error` class and the validation of names and options. |
| `include/trysac/micro_bench/statistics.hpp`, `src/statistics.cpp` | `median`, `mad`, `bootstrap_interval`, `compare`. Input validation and a local SplitMix64 generator. |
| `include/trysac/micro_bench/text.hpp`, `src/text.cpp` | `to_json` (fixed field order, strict UTF-8 check, JSON escaping) and `verdict_name`. |
| `include/trysac/micro_bench/microbench.hpp` | `run<Clock>`, `do_not_optimize` and the umbrella include. |

## Flow of `run`

1. Validate the name and the options.
2. Calibrate: start at one iteration per sample and double it until one sample lasts at least `min_sample_time` or `max_iterations` is reached.
3. Collect `samples` samples, each the elapsed time of `iterations` calls divided by `iterations`.
4. Compute the median, the MAD and a percentile bootstrap interval of the median.

## Decisions

- The clock is a template parameter, so tests inject a fake clock and do not depend on real time. A clock that goes backwards counts as zero elapsed time.
- The bootstrap uses SplitMix64 with a fixed default seed. The standard distributions are not portable between standard libraries, so the generator is local and gives the same interval on every platform.
- `compare` uses closed intervals: touching intervals are `inconclusive`.
- Every public function that takes caller data enforces a named limit and throws `Error` with a stable `code()`. `Error` derives from `std::invalid_argument`.
- `do_not_optimize` takes the address of the value in an empty inline-asm statement with a memory clobber on GCC and clang, and reads one byte through a volatile pointer elsewhere.
- The process test starts the unit-test binary itself (Linux only, `posix_spawn`, no shell) with one test case selected, and parses the JSON line it prints. The build definition does not provide a separate example executable.
