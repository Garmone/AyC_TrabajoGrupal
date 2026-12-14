# ADR-0003: Portable seeded random numbers

- **Status:** Accepted
- **Date:** 2026-12-14

## Context

Problem 2 draws growth rates, initial productions and contact matrices at random, and the assignment requires recording the seeds so experiments can be reproduced. The standard fixes the output of `std::mt19937_64`, but not that of `std::uniform_real_distribution` or `std::bernoulli_distribution`: the same seed gives different numbers with GCC, Clang and MSVC. The teacher may build with a different compiler from ours.

## Decision

All randomness goes through `common::Rng` (`src/common/rng.hpp`): a `std::mt19937_64` seeded explicitly, mapped to `[0, 1)` by our own code (top 53 bits × 2⁻⁵³). Uniform and Bernoulli draws are built on that. Draws happen in a fixed, documented order, and every program prints the seed it used.

## Alternatives considered

- **`std::*_distribution`:** not reproducible across standard libraries.
- **`rand()`:** implementation-defined, low quality, global state.
- **A third-party RNG library:** adds a dependency for something that fits in 20 lines.

## Consequences

- A seed reproduces the same agents and matrices on any conforming compiler. `tests/test_common.cpp` checks the engine against the value the standard fixes.
- Changing the order of draws changes which agents a seed produces. Old results then need rerunning, and the change must be noted in the CHANGELOG.
