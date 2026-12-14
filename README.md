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
./build/release/diffusion [out_dir]         # default out_dir: data/diffusion
./build/release/agents [seed] [out_dir]     # default seed: 2026, out_dir: data/agents
uv run analysis/plot_initial.py             # reads data/, writes figures/
```

Every run that uses random numbers prints its seed. Record it with the results: the same seed gives the same agents and contact matrices on any compiler (see [ADR-0003](docs/adr/0003-portable-random-numbers.md)).

## Reproducing the report

Each experiment in the report lists the command, parameters and seed that produced its data. The compiler, flags and hardware used for timings are in the report's section on Problem 2.5.
