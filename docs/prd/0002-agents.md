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
- Contact matrices: A (n×n) and B (m×m) symmetric with zero diagonal, one draw per unordered pair. D (n×m), all with probability p. Fixed for a run, drawn from their own `common::Rng` (the matrix seed) in the order set by [ADR-0004](../adr/0004-separate-agent-and-matrix-seeds.md).
- Two seeds per run: the agent seed (rates and initial state) and the matrix seed. Both printed and written with the output.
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

## References

Course bibliography in [`../references/`](../references/), both by the course's teacher and coauthors (CC BY 4.0):

- Gracia-Lázaro, Hernández, Borge-Holthoefer, Moreno (2018). *The joint influence of competition and mutualism on the biodiversity of mutualistic ecosystems.* Sci. Rep. 8:9253. [PDF](../references/gracia-lazaro-2018-competition-mutualism.pdf)
- Borge-Holthoefer, Baños, Gracia-Lázaro, Moreno (2017). *Emergence of consensus as a modular-to-nested transition in communication dynamics.* Sci. Rep. 7:41673. [PDF](../references/borge-holthoefer-2017-consensus-nested.pdf)

Both use the Bastolla et al. mutualistic dynamics on a bipartite network (plants–pollinators, users–memes). Our model is a simplified version of it, which is useful for the discussion and for "what if" questions at the defence:

- Their synergy (mutualism) saturates through a Holling term γ₀M/(1 + hγ₀M). Ours is linear in the mean of the other set.
- Their competition between two agents is weighted by the partners they share (W_ij = Σ_k K_ik K_jk). Ours uses a random contact matrix A that is independent of D.
- They count an agent as extinct below 10⁻⁹ and study how many survive. In our model a zero production gets derivative s·mean(Y) ≥ 0, so no agent goes extinct (P2.3).
- Network structure (nested vs modular) changes survival in their results. That is the idea behind our P2.4, with random contacts instead of real networks.

## Open questions

- None. The seed scheme was settled in [ADR-0004](../adr/0004-separate-agent-and-matrix-seeds.md).
