# ADR-0004: Separate seeds for agents and contact matrices

- **Status:** Accepted
- **Date:** 2026-12-16

## Context

Experiment P2.4 compares the global model with at least three independent contact matrices while keeping the growth rates and initial productions fixed. With a single seed, the same seed always gives the same matrices, so getting new matrices for the same agents would mean skipping draws or reseeding by hand. P2.2 and P2.4 also compare the global model with the contact model, and the agents must be the same in both whether or not matrices are drawn.

## Decision

Problem 2 takes two seeds, each feeding its own `common::Rng`:

- **Agent seed:** growth rates and initial productions, drawn in the order r_x, r_y, x, y (`random_initial_state`).
- **Matrix seed:** the contact matrices A, B and D, drawn in this order:
  1. A: one uniform draw per unordered pair (i, u) with i < u, row by row, copied to (u, i). The diagonal is not drawn.
  2. B: the same for the pairs (j, v) with j < v.
  3. D: one uniform draw per entry (i, j), row by row.

  A contact exists when its draw is below p. Every possible contact is drawn whatever p is.

Every run prints and writes both seeds. The global model draws no matrices and records the matrix seed as unused.

## Alternatives considered

- **One seed, agents drawn first and then the matrices:** the agents stay fixed when p changes, but new matrices for the same agents need a different seed, which also changes the agents.
- **One seed per matrix:** three seeds to record for every run, and P2.4 never needs to vary A, B and D separately.

## Consequences

- P2.4 runs one agent seed with matrix seeds such as 1, 2 and 3. The global run uses the same agent seed.
- Because every contact is drawn whatever p is, the same matrix seed with a larger p keeps every contact it had and adds more. Results for different p values then differ only because of p, and p = 1 gives every contact.
- Changing n or m changes every draw after the first set, so runs of different sizes (P2.5) share distributions but not agents. That is what the assignment asks for.
- The output of every Problem 2 run has to record two seeds.
