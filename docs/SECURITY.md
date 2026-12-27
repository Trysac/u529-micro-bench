# Security notes

## Threat model

`micro-bench` is a library without network or file I/O. Its inputs are benchmark names, option values, sample vectors and results supplied by the caller.

### Defended

- **Untrusted input**: names, options, samples and results are validated. Invalid values throw `microbench::Error` with a stable `code()`: `invalid_name`, `invalid_option`, `empty_samples`, `input_too_large`, `non_finite_sample` and `invalid_result`.
- **Size limits**: names are bounded by `kMaxNameLength`, samples by `kMaxSamples` (10000), bootstrap resamples by `kMaxResamples` (100000), statistics inputs by `kMaxStatisticsInput`, iterations by `kMaxIterations` (2^40) and sample time by 60 s.
- **Malformed text in output**: `to_json` requires valid UTF-8 names with no overlong forms, no surrogates and nothing above U+10FFFF, and escapes quotes, backslashes and control characters.
- **Non-finite numbers**: NaN and infinite values are rejected before they reach the JSON output or the comparison.
- **Memory safety**: the code uses `std::string`, `std::vector` and `at()` access rather than raw buffers.

### Not defended

- **Timing and side channels**: the harness measures wall-clock time and does not hide timing from other code on the same machine.
- **Clock manipulation**: a clock that goes backwards is treated as zero elapsed time; the library does not detect a clock that is tampered with.
- **Optimizer behaviour**: `do_not_optimize` relies on the optimizer keeping volatile stores of the value's bytes. Checked in the assembly for GCC 16 at -O2 and -O3 only; clang was not available, so clang is unverified. The unit tests do not check the generated code. Heap memory the value points to is not kept.
- **Bootstrap determinism is not secrecy**: the fixed seed makes results repeatable and is not a cryptographic generator.
- **Trust of the caller**: the caller's function under test runs with the caller's privileges; the library does not sandbox it.

### Supply chain and tooling

- The library uses the standard library only. Build tools are pinned by `vcpkg.json`'s `builtin-baseline`, with exact overrides for direct dependencies.
- Gates run clang-tidy and the compiler with warnings as errors. The factory's Semgrep rules check for `system`, `popen`, unbounded `strcpy` and `sprintf`, and non-literal format strings.
- `gitleaks` scans for secrets locally and in CI. `.env` files are git-ignored.
- CI workflow actions are pinned by commit SHA, and Dependabot checks updates weekly.

## Publishing

Releases are git tags. Publishing to a vcpkg registry or ConanCenter needs a maintainer account and a reviewed port, which are never stored in the repository.
