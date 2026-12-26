# Testing

## Running

```sh
cmake -P scripts/check.cmake -- tests   # Catch2 tests under llvm-cov
cmake -P scripts/check.cmake            # every gate, as CI and the factory run it
```

## Test files

All tests are in `tests/` and link into one Catch2 executable.

- `statistics_test.cpp`: `median` and `mad` examples, empty, non-finite and oversized inputs, bootstrap determinism for a fixed seed, bootstrap of constant and single samples, invalid bootstrap parameters, and `compare` for faster, slower, inconclusive, touching and invalid intervals.
- `text_test.cpp`: `to_json` field order, fractional numbers, escaping of quotes, backslashes and control characters, valid and invalid UTF-8, bad names and non-finite numbers, and `verdict_name`.
- `text_properties_test.cpp`: generated inputs checking `median` and `mad` against a naive reference, order, scale and shift invariance, bootstrap ordering and repeatability, `compare` antisymmetry and overlap, and the `to_json` round trip of the median.
- `types_test.cpp`: the `Error` class, `validate_name` and `validate_options` for every out-of-range field.
- `run_test.cpp`: `run` with the fake clock (exact statistics, calibration to 16 iterations, `max_iterations` cap, backwards clock), repeatable intervals, `run` with the default steady clock, rejected names and options, `do_not_optimize`, and the `trysac::micro_bench` namespace alias.
- `process_test.cpp`: the example case that prints a `MICROBENCH_JSON` line, and a Linux-only test that runs the test binary as a separate process and parses that line. On other platforms the second test only reports success.
- `fake_clock.hpp`: a test helper clock whose time moves only when the benchmarked function advances it.

The test run fixes the random seed for the generated inputs.

## Policy

- The gate enforces line coverage of the library (`include/` and `src/`, measured by llvm-cov) at or above 80 %.
- Tests exercise the public API and assert returned values, thrown exceptions (`CHECK_THROWS_MATCHES`) and their messages.
- Property tests draw inputs with Catch2 generators (`GENERATE(take(...))`) and check invariants.
- Tests are deterministic: no network, no wall clock, no dependence on test order.

## Layout

One `*_test.cpp` file per area in `tests/`, plus the `fake_clock.hpp` helper. No fixture directory exists.
