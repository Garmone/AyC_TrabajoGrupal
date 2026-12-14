# Roadmap

What comes next, in order. One line per item; link a PRD once one exists.
When an item ships, delete it here and add it to `CHANGELOG.md`.

Last reviewed: 2026-12-14

## Now

Being built, at most one or two items. Each with its next step and any blocker: this is the handoff between sessions.

- _(nothing in progress)_ The scaffold is done. Next step: split the two problems between team members.

## Next

Agreed, waiting to start.

- Problem 1: FTCS step with Neumann/Dirichlet ends, then experiments 1–5. [PRD-0001](prd/0001-diffusion.md)
- Problem 2: Euler integrator (global model), then contact matrices, then experiments 1–5. [PRD-0002](prd/0002-agents.md)
- Choose the report tool (LaTeX/Typst/Word) and add a `report/` folder.
- Decide a CLI/config format for experiments (arguments vs. one executable per experiment), and record it as an ADR.

## Later

Ideas, not committed. Each must earn its place.

- A script that reruns every experiment and regenerates all figures, for the final hand-in.

## Decided against

Kept so they aren't proposed again. The reasons are in the ADRs.

- Rust, plain C and MSVC ([ADR-0002](adr/0002-cpp-simulation-python-analysis.md)).
- `std::*_distribution` for random numbers ([ADR-0003](adr/0003-portable-random-numbers.md)).
