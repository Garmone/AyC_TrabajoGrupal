#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "common/rng.hpp"

// Problem 2: two sets of agents X (n) and Y (m) with logistic growth, competition
// within each set and synergy between sets. Primes in the assignment (r', K', s', c')
// are the _y fields here.
namespace agents {

// Defaults are the assignment's reference configuration (section 2.3).
struct Params {
    std::size_t n = 100;
    std::size_t m = 100;
    double k_x = 10.0;
    double k_y = 10.0;
    double s_x = 0.05;  // synergy received by X from Y
    double s_y = 0.05;
    double c_x = 0.02;  // competition within X
    double c_y = 0.02;
    double p = 0.3;  // contact probability (phase 2); p = 1 is the global model
    double r_min = 0.1;
    double r_max = 0.2;
    double init_min = 0.5;
    double init_max = 1.5;
    double dt = 0.05;
    double t_end = 200.0;
    double abort_above = 1e4;  // stop a run on productions above this or non-finite values
};

// Per-agent growth rates and the current productions of both sets.
struct State {
    std::vector<double> r_x, r_y;
    std::vector<double> x, y;
};

// Draws rates and initial productions in a fixed order: r_x, r_y, x, y. Keep the
// order so that a seed means the same agents across experiments.
State random_initial_state(const Params& p, common::Rng& rng);

}  // namespace agents
