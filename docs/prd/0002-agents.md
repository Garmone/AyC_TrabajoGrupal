# PRD-0002: Problem 2 — two sets of interacting agents

- **Status:** Accepted
- **Date:** 2026-12-14

## Problem

Integrate a system of n + m ODEs (logistic growth, competition within each set, synergy between sets) with explicit Euler, first with global interaction and then with random contact matrices, and study validation, regimes, positivity, network structure and cost. Source: section 2 of the assignment PDF.

## Users

The team (writing the report) and the teacher (rerunning experiments, asking for changes at the defense).

## Goals

- One integrator for the global model and the contact-matrix model (p = 1 must reproduce the global model up to rounding).
- Every run reproducible from its seed and parameters.

## Non-goals

- Higher-order integrators, unless needed to argue that a conclusion doesn't depend on Δt.
- Sparse matrix storage. The cost study asks for a direct dense implementation.

## Requirements

- Reference config: n = m = 100, K = 10, s = 0.05, c = 0.02, r ~ U[0.1, 0.2], initial ~ U[0.5, 1.5], Δt = 0.05, T = 200. Already the `Params` defaults. Initial state done: `random_initial_state`.
- Euler step: compute every derivative from the current x and y before updating anything.
- Contact matrices: A (n×n) and B (m×m) symmetric with zero diagonal, one draw per unordered pair. D (n×m), all with probability p. Fixed for a run, drawn from `common::Rng` in a documented order.
- Normalization by expected contacts: s/(p m), c/(p (n − 1)), and the same for Y.
- Abort on non-finite values or productions > 10⁴, and log it. Never clamp negatives to zero silently.
- Timing with `common::Stopwatch`, excluding matrix generation and file output.

## Acceptance criteria

- [ ] 1. With s = c = 0, error vs the exact logistic solution for Δt = 0.05 and 0.025. Then compare both Δt with interactions on.
- [ ] 2. Reference vs s = 0 vs c = 0: mean, standard deviation and a few trajectories per set.
- [ ] 3. Sign of the derivative at x_i = 0. Multiplicative vs additive competition: a simple configuration where they differ at the boundary. Model-caused vs method-caused negatives.
- [ ] 4. Global vs p = 0.3 with ≥ 3 independent matrices. p = 1 equals global up to rounding.
- [ ] 5. n = m = 50, 100, 200 (+ larger), with and without normalization (T = 10, Δt refined until conclusions hold). Operations per step O(n²) vs measured time. Report hardware, compiler and flags. Discuss precomputing the totals in the global model (O(n)).
- [ ] Predictions written before each experiment, compared with results in the report.

## Open questions

- Whether to reuse the same matrices across experiments 4 and 5 (seed scheme per experiment).
