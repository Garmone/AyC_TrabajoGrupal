# Roadmap

What comes next, in order. One line per item; link a PRD once one exists.
When an item ships, delete it here and add it to `CHANGELOG.md`.

Last reviewed: 2026-12-21

## Now

Being built, at most one or two items. Each with its next step and any blocker: this is the handoff between sessions.

- **Checkpoint 2, today (21 Dec, in class, 15 %).** Problem 2 global model done on branch `p2-euler`: Euler integrator with tests, `agents` on ADR-0005, P2.1 run and plotted (error ratio 2.000 between Δt = 0.05 and 0.025; with interactions both Δt reach the same steady state, max difference 4.7·10⁻³ during the transient). Next step: push `p2-euler`, open the PR for A to review; D writes the P2.1 results against the hypotheses. Problem 1 solver status: see A. (C)
- **ADR-0005, Proposed, adopted by `agents`.** Next step: the team accepts it, then `diffusion` moves to it (A). (A + C)
- **M2 contact matrices: PR #2 (stacked on #1).** Done; waiting for review. P2.4 results are in the commit messages and the PR. (C)
- **P2.5, branch `p2-size` (stacked on `p2-contacts`).** Runs and figures done. Results:
  - With normalisation, the final mean barely changes with n (6.04 at n = 50, 5.69 at n = 800) but the sd falls from 1.31 to 0.60, towards the global model's 0.51: fewer agents mean more relative spread in contact counts.
  - Without normalisation (T = 10), interactions grow with n: the mean tends to s/c = 2.5 and the sd falls from 1.70 to 0.14. Δt = 0.05 is unstable at n = 1600 (aborted at t = 0.6) and fine at 0.025: a numerical, not a model, effect. For n ≤ 200, changes between Δt are below 6·10⁻³ and shrink linearly with Δt.
  - Cost per step: exponent 2.05 for the dense contact model (estimate 4n² multiply-adds, about 0.7·10⁹ per second throughout), 1.03 for the global model with totals; at n = 3200, 59 ms vs 32 µs per step. Machine: i5-1035G1, 8 logical cores, 7.7 GB, Windows 11, gcc 16.2.0 -O3.
  - Next step: push and open the PR after #1 and #2, then D writes P2.5 in the report against the hypothesis. (C, D)

## Dates

Graded checkpoints from the [rubric](rubric.md). The plan works backwards from them.

| Date | Checkpoint | Weight | What must exist |
|---|---|---|---|
| 16 Dec | Initial approach (in class) | 15 % | Models, hypotheses, preliminary design (M0) |
| 21 Dec | Preliminary development (in class) | 15 % | Both solvers working and tested, first validated results, a list of difficulties found (M1) |
| 12 Jan | Final hand-in | 30 % | Code + PDF report, every experiment reproducible (M2–M4) |
| 15 Jan | Individual defence | 40 % | Everyone can explain both problems and predict what changes do (M5) |

## Next

Agreed, waiting to start. Milestones in order; within a milestone, items run in parallel. Letters are owners from the distribution below.

**M0 — Approach and conventions (by 16–17 Dec)**

- Report sections 1.3 and 2.3 (see Now).
- Agree on how experiments are run ([ADR-0005](adr/0005-one-run-per-invocation.md), see Now).
- Agree a figure style: axis labels with units, parameters in title or caption, one helper in `analysis/`. (B)

**M1 — Solvers and first results (by 21 Dec)**

- Problem 1: FTCS step with two buffers, Neumann (ghost nodes) and Dirichlet ends, stop on non-finite or huge values. Tests: symmetry kept, M_h(t) constant for Neumann up to rounding, decay for Dirichlet, λ = 0.6 detected as blow-up. [PRD-0001](prd/0001-diffusion.md) (A)
- Problem 2: Euler step for the global model, all derivatives before any update, abort above 10⁴ or non-finite, negatives reported, never clamped. Tests: s = c = 0 follows the logistic solution, x_i = 0 has derivative s·mean(Y). [PRD-0002](prd/0002-agents.md) (C)
- First validated results to show in class: P1.1 profiles, P1.2 M_h(t) = 250 held constant, P2.1 Euler vs the exact logistic for Δt = 0.05 and 0.025. (B, D)
- A short list of difficulties found and how each was handled (5 % of the checkpoint). Keep it as notes in the report draft as they come up. (everyone)

**M2 — Contact matrices (22–28 Dec)**

- A, B, D drawn from a separate matrix-seed `common::Rng` in the order of [ADR-0004](adr/0004-separate-agent-and-matrix-seeds.md): symmetric A and B with zero diagonal, one draw per unordered pair. Y's synergy uses Dᵀ. Normalise by expected contacts. Tests: symmetry, zero diagonal, density ≈ p, same seed gives the same matrices, p = 1 equals global. (C)

**M3 — Experiments (22 Dec – 8 Jan).** Each one is a CSV, a script in `analysis/`, figures, then a results section in the report compared with the hypotheses already written. Interpretation is the heaviest final criterion (10 %): every discussion separates model behaviour from numerical artefacts and quotes numbers.

- P1.1 spatio-temporal evolution, P1.2 conservation and steady state, P1.4 absorbing vs insulated ends. (B)
- P1.3 stability (λ = 0.4 vs 0.6) and convergence (Δx = 0.5, 0.25, 0.125 at t = 10, 100), P1.5 homogenisation time vs L²/α. (A)
- P2.1 validation (Δt = 0.05 vs 0.025), P2.4 global vs p = 0.3 (≥ 3 matrices) and p = 1. (C)
- P2.2 synergy and competition regimes, P2.3 positivity (additive competition variant, model vs method negatives), P2.5 size and cost (normalised vs not, T = 10, timings, hardware and flags, O(n+m) with precomputed totals). (D)

**M4 — Hand-in (9–12 Jan)**

- Script that reruns every experiment and regenerates every figure. Check it from a fresh clone. (C)
- Assemble the report: an AI-use note, every figure listing its parameters and seed, export to PDF. (B + D)
- Tag the submitted commit.

**M5 — Defence (13–15 Jan)**

- Each person explains the other problem's code and results to someone who worked on the other problem, without AI tools (they may be restricted in class).
- Rehearse "what if" questions: change a parameter, the initial condition, the boundary condition or the method, predict the result, then run it. Examples for Problem 2 from the [references](references/): saturating (Holling) synergy, competition weighted by shared partners.

## Working rules from the rubric

- The git history is graded under code quality. Commit at each milestone with a descriptive message: initial implementation, each new experiment, relevant changes, bug fixes, final version.
- A wrong hypothesis isn't penalised if it was reasoned and the discrepancy is analysed. Never edit a hypothesis after seeing the results.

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
