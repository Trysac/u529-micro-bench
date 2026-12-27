# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project
adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Changed

- `do_not_optimize` now stores each byte of the value's own object representation with a volatile store to a thread-local sink. The previous inline-asm and address-store barriers did not keep the computation under GCC -O2/-O3. Cost is one volatile store per byte of the value. Only the value's own bytes are kept, not heap memory it points to.

### Added

- Add the `microbench` C++20 harness: `run` with an injectable clock and calibration, `median`, `mad`, a seeded bootstrap interval, `compare`, `to_json` and `do_not_optimize`.
- Initial project structure from the factory utility template.
