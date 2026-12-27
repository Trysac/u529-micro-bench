# micro-bench

C++20 microbenchmark harness that reports the **median**, the **MAD** (median absolute deviation) and a **bootstrap interval** of the median instead of a mean skewed by outliers.

A mean over a noisy machine makes two equal functions look different. `micro-bench` calibrates the iteration count, collects samples and reports statistics that resist outliers. Its `compare` function returns `inconclusive` when a difference is not proven.

## Installation

The package is not published to any registry; install it from the repository. With CMake 3.29 or newer:

```cmake
include(FetchContent)
FetchContent_Declare(micro_bench GIT_REPOSITORY https://github.com/Trysac/u529-micro-bench.git GIT_TAG main)
FetchContent_MakeAvailable(micro_bench)
target_link_libraries(app PRIVATE trysac::micro_bench)
```

The library is C++20 and depends only on the standard library. `run` and `do_not_optimize` are header templates. The statistics, validation and JSON rendering are compiled from `src/` into the `micro_bench` target, so the library is not purely header-only.

## Usage

```cpp
#include <iostream>
#include "trysac/micro_bench/microbench.hpp"

int main() {
  const auto r = microbench::run("sum", [] {
    int s = 0; for (int i = 0; i < 1000; ++i) s += i; microbench::do_not_optimize(s);
  });
  std::cout << microbench::to_json(r) << '\n';
}
```

The API (all in namespace `microbench`, also available as `trysac::micro_bench`):

| Function | Purpose |
|---|---|
| `run<Clock>(name, fn, options)` | Calibrates, samples and returns a `Result` with `median_ns`, `mad_ns`, `ci_low_ns`, `ci_high_ns`, `samples` and `iterations`. The clock is a template parameter. |
| `median(values)`, `mad(values)` | Pure statistics: `median({1, 2, 3, 4, 100})` is 3, `median({1, 2, 3, 4})` is 2.5, `mad({1, 2, 3, 4, 100})` is 1. |
| `bootstrap_interval(samples, resamples, confidence, seed)` | Percentile bootstrap interval of the median with a fixed seed: the same samples give the same interval. |
| `compare(a, b)` | Returns `faster`, `slower` or `inconclusive`. Overlapping or touching intervals are always `inconclusive`. |
| `to_json(result)` | One line of JSON with the fields in a fixed order: `name`, `median_ns`, `mad_ns`, `ci_low_ns`, `ci_high_ns`, `samples`, `iterations`. |
| `verdict_name(verdict)` | Returns `faster`, `slower` or `inconclusive`. |
| `do_not_optimize(value)` | Tells the optimizer that the value is used, so the computation that produces its own bytes is kept (one volatile store per byte). Heap memory the value points to is not kept. |

Calibration starts at one iteration and doubles it until one sample lasts at least `options.min_sample_time`. With a fake clock that advances 100 ns per call and a minimum of 1000 ns it stops at 16 iterations.

### Options and limits

| Option | Default or accepted range |
|---|---|
| `samples` | 1 to 10000 (default 30) |
| `bootstrap_resamples` | 1 to 100000 |
| `confidence` | strictly between 0 and 1 |
| `min_sample_time` | more than 0 and at most 60 s |
| `max_iterations` | 1 to 2^40 |
| `seed` | default `kDefaultSeed` |

Names must not be empty and must not exceed `kMaxNameLength` bytes. `to_json` also requires the name to be valid UTF-8. Statistics functions reject non-finite samples and inputs larger than `kMaxStatisticsInput`.

### Errors

Invalid input throws `microbench::Error`, a subclass of `std::invalid_argument` with a stable `code()`:

- `empty_samples`: message `samples must not be empty`.
- `input_too_large`: too many samples.
- `non_finite_sample`: a sample is NaN or infinite.
- `invalid_option`: an option is outside its accepted range.
- `invalid_name`: the name is empty, too long or not valid UTF-8.
- `invalid_result`: a result interval is inverted or non-finite, a number to render is non-finite, or a verdict value is unknown.

Out of scope: CPU counters, multi-thread benchmarks, plots and process pinning.

## How to verify

The scripts are CMake scripts and need CMake 3.29 or newer, Ninja, clang 23 and vcpkg (`VCPKG_ROOT`):

```sh
cmake -P scripts/configure.cmake
cmake -P scripts/check.cmake
cmake -P scripts/check.cmake -- tests
```

The tests use a fake clock, so they are deterministic and need no network. One test starts the test binary as a separate process (on Linux), lets it print the JSON of a benchmark and parses that output. Statistics are also tested against a simple reference implementation with generated inputs.

Security model and limits: see [docs/SECURITY.md](docs/SECURITY.md).

## Releases

Registry publishing is prepared but nothing is uploaded.

## License

MIT. See `LICENSE`.
