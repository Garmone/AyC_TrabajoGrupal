# PRD-0001: Problem 1 — diffusion of a signal in a channel

- **Status:** Accepted
- **Date:** 2026-12-14

## Problem

Solve u_t = α u_xx on [0, L] with explicit finite differences (FTCS) and use it to study spreading, conservation, stability, convergence, boundary conditions and the diffusion time scale. Source: section 1 of the assignment PDF.

## Users

The team (writing the report) and the teacher (rerunning experiments, asking for changes at the defense).

## Goals

- A solver for insulated (Neumann) and absorbing (Dirichlet) ends, driven by `diffusion::Params`.
- Each experiment of section 1.3 reproducible from one command, with its parameters written next to the CSV.

## Non-goals

- Implicit schemes (Crank–Nicolson etc.); the assignment studies the explicit scheme.

## Requirements

- Reference config: L = 120, α = 1, Δx = 0.5, λ = 0.4 (Δt = 0.1). Already the `Params` defaults.
- u(x, 0) = 100 on |x − L/2| ≤ 1, else 0 (done: `initial_condition`).
- Update: u_i^{k+1} = u_i^k + λ(u_{i+1}^k − 2u_i^k + u_{i−1}^k), all from step k (two buffers, swap).
- Neumann ends with ghost nodes and a centred first derivative: u_{−1} = u_1, u_{N+1} = u_{N−1}. Justify this in the report.
- Dirichlet ends: u_0 = u_N = 0.
- Stop a run on non-finite or absurdly large values and report it.
- M(t) by the trapezoidal rule (done: `trapezoid`).

## Acceptance criteria

- [ ] 1. Profiles at several times and u(t) at several points, from initial spreading to near steady state.
- [ ] 2. M(t) conserved for Neumann, with the derivation from the PDE + BCs. Steady state = M/L. Separate the initial-condition discretization error (M_h(0) = 250 vs exact 200) from drift during the run.
- [ ] 3. λ = 0.4 vs λ = 0.6 (unstable; explain why it isn't physics). Then Δx = 0.25 and 0.125 at λ = 0.4, compared at common nodes at t = 10 and t = 100, with a quantified difference.
- [ ] 4. Dirichlet vs Neumann: profiles, M(t), long-time behaviour.
- [ ] 5. Homogenization time (max relative deviation from ū_h ≤ 5%) when α or L is doubled, related to L²/α.
- [ ] Predictions written before each experiment, compared with results in the report.

## Open questions

- Homogenization in experiment 5 is defined against ū_h, which only makes sense for Neumann ends.
