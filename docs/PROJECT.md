# Project record

## Objective

Header-based C++20 microbenchmark harness that reports median, MAD and a fixed-seed bootstrap interval instead of a mean skewed by outliers, with a comparison that returns inconclusive when a difference is not proven.

## Scope

- In scope: the public API documented in [README.md](../README.md), documented and tested: `run`, `median`, `mad`, `bootstrap_interval`, `compare`, `to_json`, `verdict_name` and `do_not_optimize`.
- Out of scope: CPU counters, multi-thread benchmarks, plots, process pinning, and any dependency or I/O that needs an accepted ADR.

## Timeline

| Date | Event                                                 |
| ---- | ----------------------------------------------------- |
| 2026 | Repository created from the factory utility template. |

## Effort metrics

Measured values only; a value that has not been measured stays "pending measurement".

| Metric                  | Value               |
| ----------------------- | ------------------- |
| Tokens (input / output) | 355628 / 93052      |
| Hours (human)           | pending measurement |
| Cost (USD)              | 0.9188              |
