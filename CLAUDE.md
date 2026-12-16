# CLAUDE.md — Prácticas de métodos numéricos

Group assignment for Análisis y Cálculo (USJ, 2026–27): a diffusion PDE and a two-population agent ODE system, studied through numerical experiments. The deliverables are reproducible code and a PDF report. Every team member must be able to explain all of the code at the defense, so keep it plain and readable rather than clever.

The assignment (Spanish) is `docs/10_practicas_metodos_numericos_2026-27.pdf`. The PRDs in `docs/prd/` turn it into checklists. The grading rubric is `docs/rubric.md`: the git history is graded too, so commit each milestone (new experiment, relevant change, bug fix) with a descriptive message.

## Project memory

[`docs/README.md`](docs/README.md) is the index. Read only what the task needs. Before ending a piece of work, update `docs/roadmap.md` (Now), `CHANGELOG.md` (Unreleased) and add an ADR for any new hard-to-reverse decision.

## Commands

```bash
cmake --preset release && cmake --build --preset release    # build
ctest --preset release                                      # must pass before saying "done"
cmake --build --preset release --target format-check        # must pass; `--target format` fixes
uv sync                                                     # Python env for analysis/
uv run ruff check . && uv run ruff format --check .         # must pass before saying "done"
./build/release/diffusion        ./build/release/agents [seed]
uv run analysis/<script>.py
```

On Windows, GCC, CMake and Ninja come from WinLibs (`mingw64\bin` on the user PATH). An old shell may not have it on PATH yet.

## Stack

- C++20, CMake presets + Ninja, GCC (WinLibs on Windows). [ADR-0002](docs/adr/0002-cpp-simulation-python-analysis.md)
- Python 3.12+ via uv for plots and analysis: numpy, pandas, matplotlib, ruff. [ADR-0002](docs/adr/0002-cpp-simulation-python-analysis.md)
- No C++ dependencies. Tests are plain executables using `tests/check.hpp`, run by CTest.

## Architecture

```
src/common/      header-only helpers: Rng (portable seeded RNG), CsvWriter, Stopwatch
src/diffusion/   Problem 1: diffusion_lib (Params, solver) + diffusion executable
src/agents/      Problem 2: agents_lib (Params, State, model) + agents executable
tests/           one test_<lib>.cpp per library, registered in CMakeLists.txt
analysis/        Python scripts: read data/, write figures/
data/            simulation output (gitignored, regenerate it)
figures/         figures used in the report
docs/            assignment PDF, roadmap, PRDs, ADRs
```

- The simulation code computes and writes CSV. All plotting and post-processing happens in `analysis/`.
- Model code lives in the `*_lib` libraries so tests can call it. `main.cpp` only parses arguments, runs and writes.
- All random numbers go through `common::Rng`, seeded explicitly, and the seed is printed and written next to the output. Never use `std::*_distribution` (implementation-defined, see [ADR-0003](docs/adr/0003-portable-random-numbers.md)) or `rand()`.
- Draw random numbers in a fixed, documented order so a seed always means the same agents and matrices.
- CSV columns get explicit headers. Doubles are written at full precision.

## Don'ts

- Don't add `-ffast-math` or `-Ofast`: they break the NaN/inf checks the assignment requires.
- Don't clamp negative productions to zero in Problem 2 (the assignment forbids it). Detect them and report them.
- Don't update variables in place during a time step: FTCS and Euler compute every new value from the previous step only.
- Don't commit `data/` or `build/`.
- Don't add C++ or Python dependencies without asking the team.
