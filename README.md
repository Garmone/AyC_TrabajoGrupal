# Prácticas de métodos numéricos - Análisis y Cálculo 2026–27

Group assignment: study two dynamical systems through computational experiments.
The assignment is [`docs/10_practicas_metodos_numericos_2026-27.pdf`](docs/10_practicas_metodos_numericos_2026-27.pdf).

1. **Diffusion of a signal in a channel**: the heat equation solved with explicit finite differences (`src/diffusion/`).
2. **Two interacting sets of agents**: logistic growth with competition and synergy, solved with explicit Euler (`src/agents/`).

The simulations are C++20 and write CSV files to `data/`. Plots and analysis are Python scripts in `analysis/` that write to `figures/`.

## Requirements

- A C++20 compiler and CMake ≥ 3.25 with Ninja.
  - Windows: `winget install BrechtSanders.WinLibs.POSIX.UCRT` (GCC, CMake and Ninja in one package; open a new terminal afterwards).
  - Linux: `sudo apt install g++ cmake ninja-build`. macOS: `brew install cmake ninja` (plus Xcode command line tools).
- [uv](https://docs.astral.sh/uv/) for the Python analysis.
- Optional: `uv tool install clang-format` for the format targets.

## Build and test

```bash
cmake --preset release            # or: debug (bounds-checked std::vector)
cmake --build --preset release
ctest --preset release
```

Executables end up in `build/release/`.

## Run

```bash
./build/release/diffusion [out_dir]                       # default out_dir: data/diffusion
./build/release/agents --help                             # every flag with its default
./build/release/agents --dt 0.025 --s_x 0 --out data/try  # one run, any parameter changed
uv run analysis/run_experiments.py P2.1                   # rerun an experiment into data/P2.1/
uv run analysis/plot_p2_1.py                              # reads data/, writes figures/
uv run analysis/run_experiments.py P2.5-cost              # timings: close other programs first
uv run analysis/plot_initial.py
```

`agents` does one run per invocation and writes a run folder: `params.csv` (every parameter and seed used), `initial.csv`, `series.csv`, `trajectories.csv`, `final.csv` and `summary.csv` (status, steps, timing, compiler). A run that blows up stops with `status=aborted` in `summary.csv`. See [ADR-0005](docs/adr/0005-one-run-per-invocation.md). `--interaction contacts --p 0.3 --matrix_seed 1` runs the contact-matrix model, and also writes `degrees.csv` (each agent's number of contacts). `--normalise false` drops the interaction denominators. `--competition additive` drops the factor x_i from the competition term (P2.3). `--x0 0.1,5` and `--y0 ...` set the initial productions instead of drawing them; the growth rates still come from the seed.

Every run that uses random numbers prints its seeds. Record them with the results: the same seed gives the same agents and contact matrices on any compiler (see [ADR-0003](docs/adr/0003-portable-random-numbers.md)). Problem 2 has two seeds, one for the agents and one for the contact matrices, so the matrices can change while the agents stay fixed (see [ADR-0004](docs/adr/0004-separate-agent-and-matrix-seeds.md)).

## Reproducing the report

```bash
uv run analysis/reproduce.py    # build, test, rerun every experiment, regenerate every figure
```

From a fresh clone this takes about 3.5 minutes on the machine in the report. Every run is seeded, so the data and figures come out byte-identical, except `p2_5_cost.png` and the P2.5-cost timings, which depend on the machine. Problem 1 is not in it yet.

Each experiment in the report lists the command, parameters and seed that produced its data. The compiler, flags and hardware used for timings are in the report's section on Problem 2.5.
