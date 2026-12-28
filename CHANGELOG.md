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
- `common::Args`: `--name value` flag parser that rejects unknown or malformed flags and lists the values used.
- Problem 2: explicit Euler for the global model, O(n + m) per step through the set totals. Stops on non-finite values or |production| > 10⁴, records negatives without clamping. Tests against the exact logistic solution (first order in Δt), the derivative at zero, direct sums and in-place updates.
- `analysis/run_experiments.py` (experiments as run lists) with P2.1, and `analysis/plot_p2_1.py` with its two figures.
- Problem 2: contact matrices A, B and D drawn from the matrix seed in the order of ADR-0004, and the contact model with direct dense sums (`--interaction contacts`). `--normalise false` for P2.5. Contact runs also write `degrees.csv`. Tests include p = 1 reproducing the global model to 1e-12.
- P2.4 run list and `analysis/plot_p2_4.py`: mean and sd over time per run, and final production against r and the contact counts, with R² of linear fits.
- P2.5 run lists (`P2.5` for the dynamics, `P2.5-cost` for timings with a warm-up run) and `analysis/plot_p2_5.py`: dynamics against n with and without normalisation, Δt check, and time per step against the O(n²) and O(n) estimates. `run_experiments.py` records the machine in `machine.csv`.
- `analysis/reproduce.py`: builds, runs the tests, reruns every experiment and regenerates every figure. Checked from a fresh clone: all 235 data files and every figure except `p2_5_cost.png` (timings) match the committed results byte for byte.
- Problem 2: additive competition (`--competition additive`, P2.3), which drops the factor x_i so the term does not vanish at x_i = 0, in the global and the contact model. `--x0` and `--y0` set the initial productions explicitly; the rates still come from the seed. Tests: direct sums and p = 1 for both forms, the derivative at x_i = 0, and the H3 configuration crossing zero only with the additive form.
- P2.2 run list and `analysis/plot_p2_2.py`: reference, no synergy and no competition on the same agents (plus no synergy to T = 1000), with mean and sd over time against the H2 predictions, representative trajectories and final production against r.
- P2.3 run list and `analysis/plot_p2_3.py`: n = m = 2, s = 0, c = 1, x(0) = (0.1, 5), both competition forms with dt from 0.4 to 0.00078125; trajectories, crossing time against dt and the Euler factor 1 + dt g.
- `reproduce.py` also runs the P2.2 and P2.3 plots.

### Changed

- Ignore the Word report draft and Office lock files.
- ADR-0005 accepted by the team: one run per invocation, experiments as run lists, the per-run CSV layout.
- `agents` takes flags and writes a run folder (ADR-0005) instead of positional arguments and a single `initial.csv`.

### Fixed

- `agents` rejects a `t_end` that is not a whole multiple of `dt`, instead of stopping short of it (`--t_end 1 --dt 0.3` ended at t = 0.9; `dt > t_end` ran no steps).
- `agents` rejects `r_min > r_max`, `init_min > init_max`, `abort_above <= 0` (every run stopped at t = 0) and a negative `series_every`.
- `agents --track` rejects an index outside a set instead of dropping it. The default is the first five agents, or fewer when a set is smaller, so small runs still work. CTest now also runs two command-line checks of `agents`.
- `run_experiments.py` empties each run folder before the run, so a file from an earlier run with other flags (an old `series.csv` after switching to `series_every 0`) is never read as current.
