# Changelog

All notable changes to this project are documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- Project scaffold: CMake presets, GCC warnings, CTest tests, clang-format targets.
- Shared helpers: portable seeded `Rng`, `CsvWriter`, `Stopwatch`.
- Problem 1: reference parameters, initial condition, trapezoidal rule; `diffusion` writes the initial condition.
- Problem 2: reference parameters and seeded initial state; `agents` writes the initial agents.
- Python analysis environment (uv) with `analysis/plot_initial.py`.
- Roadmap with milestones M0–M5 dated to the graded checkpoints, and a proposed team distribution.
- Grading rubric (`docs/rubric.md`) and the two Problem 2 references (`docs/references/`), summarised in PRD-0002.
- ADR-0004: Problem 2 uses separate seeds for the agents and the contact matrices, with a fixed draw order for A, B and D.
- ADR-0005 (proposed): one run per invocation with a flag per parameter, experiments as Python run lists, and the per-run CSV layout.

### Changed

- Ignore the Word report draft and Office lock files.
