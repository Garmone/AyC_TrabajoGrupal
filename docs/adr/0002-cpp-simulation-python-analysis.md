# ADR-0002: C++20 for the simulations, Python for analysis, CSV in between

- **Status:** Accepted
- **Date:** 2026-12-14

## Context

The assignment requires the simulation core in C, C++ or Rust, writing TXT or CSV, and allows any tool for analysis and plots. The teacher must be able to build and run the code from instructions. Every team member must understand the code for the defense. Team members use Windows, and possibly Linux or macOS.

## Decision

- Simulations in C++20, built with CMake presets and Ninja. GCC on all platforms (WinLibs MinGW-w64 on Windows). No third-party C++ libraries.
- Each run writes CSV with headers and full double precision to `data/`.
- Plots and post-processing in Python 3.12+ managed by uv (numpy, pandas, matplotlib), in `analysis/`.

## Alternatives considered

- **Rust:** simpler cross-platform builds and stricter safety checks. Not chosen: the team picked C++.
- **C:** more manual code (memory, CSV, argument handling) for no gain at these problem sizes.
- **MSVC on Windows:** a multi-GB install, and a different compiler from teammates on Linux/macOS.
- **Plotting from C++:** slower to iterate on figures; rerunning a plot should not rerun a simulation.

## Consequences

- One build command on every platform (`cmake --preset release`). The release flags are the ones to report for timings.
- Debug builds enable `_GLIBCXX_ASSERTIONS`, so out-of-range vector indexing aborts instead of corrupting results.
- Plots can be redone without rerunning simulations; data files are the interface between the two halves.
- Two toolchains to install (C++ and uv).
