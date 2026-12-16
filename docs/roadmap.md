# Roadmap

What comes next, in order. One line per item; link a PRD once one exists.
When an item ships, delete it here and add it to `CHANGELOG.md`.

Last reviewed: 2026-12-16

## Now

Being built, at most one or two items. Each with its next step and any blocker: this is the handoff between sessions.

- _(nothing in progress)_ Next step: the team confirms the distribution below, then M0. Deadline: to be published on the PDU.

## Next

Agreed, waiting to start. Milestones in order; within a milestone, items run in parallel. Letters are owners from the distribution below.

**M0 — Conventions (everyone, before any solver code)**

- Decide how experiments are run (one executable per problem with an experiment argument, or one per experiment) and the CSV layout per experiment. Record it as an ADR. (A + C propose)
- Decide a seed scheme per experiment for Problem 2 (closes the open question in [PRD-0002](prd/0002-agents.md)). (C)
- Agree a figure style: axis labels with units, parameters in title or caption, one helper in `analysis/`. (B)

**M1 — Solvers with tests**

- Problem 1: FTCS step with two buffers, Neumann (ghost nodes) and Dirichlet ends, stop on non-finite or huge values. Tests: symmetry kept, M_h(t) constant for Neumann up to rounding, decay for Dirichlet, λ = 0.6 detected as blow-up. [PRD-0001](prd/0001-diffusion.md) (A)
- Problem 2: Euler step for the global model, all derivatives before any update, abort above 10⁴ or non-finite, negatives reported, never clamped. Tests: s = c = 0 follows the logistic solution, x_i = 0 has derivative s·mean(Y). [PRD-0002](prd/0002-agents.md) (C)
- Report: write sections 1.3 and 2.3 (algorithm and experiment design) from the PRDs. Fix the wording issues in 1.1 and 1.2. (B: 1.3, D: 2.3)

**M2 — Contact matrices**

- A, B, D drawn from `common::Rng` in a documented order: symmetric A and B with zero diagonal, one draw per unordered pair. Y's synergy uses Dᵀ. Normalise by expected contacts. Tests: symmetry, zero diagonal, density ≈ p, same seed gives the same matrices, p = 1 equals global. (C)

**M3 — Experiments.** Each one is a CSV, a script in `analysis/`, figures, then a results section in the report compared with the hypotheses already written.

- P1.1 spatio-temporal evolution, P1.2 conservation and steady state, P1.4 absorbing vs insulated ends. (B)
- P1.3 stability (λ = 0.4 vs 0.6) and convergence (Δx = 0.5, 0.25, 0.125 at t = 10, 100), P1.5 homogenisation time vs L²/α. (A)
- P2.1 validation (Δt = 0.05 vs 0.025), P2.4 global vs p = 0.3 (≥ 3 matrices) and p = 1. (C)
- P2.2 synergy and competition regimes, P2.3 positivity (additive competition variant, model vs method negatives), P2.5 size and cost (normalised vs not, T = 10, timings, hardware and flags, O(n+m) with precomputed totals). (D)

**M4 — Hand-in**

- Script that reruns every experiment and regenerates every figure. Check it from a fresh clone. (C)
- Assemble the report: an AI-use note, every figure listing its parameters and seed, export to PDF. (B + D)
- Defence prep: each person explains the other problem's code and results to someone who worked on the other problem. (everyone)

## Proposed distribution

Four people, each owning one half of a problem. Every PR is reviewed by someone from the *other* problem, so that everyone can explain all of the code at the defence.

| Person | Area | Code | Experiments | Report |
|---|---|---|---|---|
| A | P1 numerics | FTCS solver, boundaries, blow-up check, tests | P1.3, P1.5 | Ghost-node justification, P1.3, P1.5 |
| B | P1 analysis | Figure helper, P1 plotting scripts | P1.1, P1.2, P1.4 | 1.3 design, P1.1, P1.2, P1.4 |
| C | P2 numerics | Euler integrator, contact matrices, tests, rerun-all script | P2.1, P2.4 | P2.1, P2.4 |
| D | P2 analysis | Additive-competition variant, timing harness, P2 plotting scripts | P2.2, P2.3, P2.5 | 2.3 design, P2.2, P2.3, P2.5 |

Reviewers: A ↔ C review each other's solvers; B ↔ D review each other's scripts and report sections.

With **three people**: A takes all of Problem 1 (A + B above), C and D stay as they are, and report assembly is shared.

Load: Problem 2 has more code (matrices, timing) and Problem 1 more report text (derivations, boundary justification), so the four shares come out roughly equal. P2.5 is the longest single experiment, so it can borrow help from A once Problem 1 is done.

## Later

Ideas, not committed. Each must earn its place.

- Move the Word report into a `report/` folder under version control once the team agrees.

## Decided against

Kept so they aren't proposed again. The reasons are in the ADRs.

- Rust, plain C and MSVC ([ADR-0002](adr/0002-cpp-simulation-python-analysis.md)).
- `std::*_distribution` for random numbers ([ADR-0003](adr/0003-portable-random-numbers.md)).
