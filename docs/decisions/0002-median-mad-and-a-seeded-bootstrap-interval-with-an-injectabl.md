# Median, MAD and a seeded bootstrap interval with an injectable clock

Status: accepted (generated, pending human review)

## Context

Benchmarks on shared machines are noisy; a mean is skewed by outliers, and two equal functions can look different. The harness must be deterministic to test and must say when a difference is not proven.

## Decision

Report the median, the MAD and a percentile bootstrap interval of the median. The clock is a template parameter so tests use a fake clock. The bootstrap uses a local SplitMix64 generator with a fixed default seed, so the same samples give the same interval on every platform. Calibration doubles the iterations from 1 until a sample lasts at least min_sample_time. compare returns faster or slower only for disjoint intervals; touching or overlapping intervals are inconclusive. All errors are one Error class deriving from std::invalid_argument with a stable code.

## Consequences

Results resist outliers and tests are exact and repeatable. The percentile bootstrap with few samples gives coarse intervals, and the modulo reduction has a negligible bias. The bootstrap cost is samples times resamples, so both are capped. Statistics, validation and JSON are compiled sources, not header-only, because the build template requires them. The separate-process test uses the unit-test binary itself and is implemented for Linux only.
