#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <vector>

#include "common/rng.hpp"

// Problem 2: two sets of agents X (n) and Y (m) with logistic growth, competition
// within each set and synergy between sets. Primes in the assignment (r', K', s', c')
// are the _y fields here.
namespace agents {

// global: every agent interacts with every other one (section 2.1).
// contacts: only through the random contact matrices A, B and D (section 2.2).
enum class Interaction { global, contacts };

// multiplicative: the competition term of the assignment, c x_i times the mean of the
// others. additive: the same without the factor x_i (P2.3), so it does not vanish at x_i = 0.
enum class Competition { multiplicative, additive };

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
    double abort_above = 1e4;  // stop a run on |production| above this or non-finite values
    Interaction interaction = Interaction::global;
    Competition competition = Competition::multiplicative;
    // false drops the denominators of the interaction terms (m, n - 1, ... or p m,
    // p (n - 1), ...), as P2.5 asks.
    bool normalise = true;
};

// Throws std::invalid_argument for parameters the model is not defined for (n, m < 2,
// dt <= 0, t_end not a whole multiple of dt, ...).
void validate(const Params& p);

// Per-agent growth rates and the current productions of both sets.
struct State {
    std::vector<double> r_x, r_y;
    std::vector<double> x, y;
};

// Draws rates and initial productions in a fixed order: r_x, r_y, x, y. Keep the
// order so that a seed means the same agents across experiments.
State random_initial_state(const Params& p, common::Rng& rng);

// Contact matrices of section 2.2, dense and row-major, every entry 0 or 1:
// A(i, u) = a[i * n + u], B(j, v) = b[j * m + v], D(i, j) = d[i * m + j].
// Empty for the global model.
struct Contacts {
    std::vector<std::uint8_t> a;  // n x n, competition within X: symmetric, zero diagonal
    std::vector<std::uint8_t> b;  // m x m, competition within Y: symmetric, zero diagonal
    std::vector<std::uint8_t> d;  // n x m, synergy between X and Y
};

// Draws A, B and D with contact probability p.p, in the order of ADR-0004: A upper
// triangle row by row (copied to the lower one), then B the same way, then D row by row.
// Every possible contact is drawn whatever p is, so with the same seed a larger p keeps
// every contact of a smaller one.
Contacts draw_contacts(const Params& p, common::Rng& matrix_rng);

// dx/dt and dy/dt at the current state, for the model in p.interaction and p.competition.
// Global: the sums over the other agents of a set are the set total minus the agent
// itself, so a call costs O(n + m) instead of O(n^2 + m^2).
// Contacts: the direct dense products A x, B y, D y and D^T x, O(n^2 + m^2 + n m).
// contacts is ignored by the global model.
void derivatives(const Params& p, const Contacts& contacts, const State& s, std::vector<double>& dx,
                 std::vector<double>& dy);

// Buffers for the derivatives, reused across steps to avoid allocating in the loop.
struct Scratch {
    std::vector<double> dx, dy;
};

// One explicit Euler step: every derivative is computed from the current state before
// any production is updated.
void euler_step(const Params& p, const Contacts& contacts, State& s, Scratch& scratch);

struct RunResult {
    bool aborted = false;
    std::string reason;  // "non_finite" or "too_large" when aborted
    std::size_t steps = 0;
    double t_final = 0.0;
    double first_negative_t = std::numeric_limits<double>::quiet_NaN();  // NaN: never
    double min_production = std::numeric_limits<double>::infinity();
    double wall_seconds = 0.0;  // the step loop only, sampling callbacks included
};

using SampleFn = std::function<void(double t, const State& s)>;

// Integrates from t = 0 to t_end in round(t_end / dt) steps, with t = k dt. Before
// each step, the state is checked: a non-finite production or one above abort_above
// (in absolute value) stops the run. Negative productions are recorded, never changed.
// sample is called at t = 0 and then at the first step with t >= each multiple of
// sample_every, and once more on the state that stopped an aborted run.
// sample_every = 0 never calls it; a negative one throws std::invalid_argument.
RunResult integrate(const Params& p, const Contacts& contacts, State& s, double sample_every,
                    const SampleFn& sample);

// Mean, population standard deviation, extremes and count of negative values of one set.
struct SetStats {
    double mean, sd, min, max;
    std::size_t negatives;
};

SetStats set_stats(const std::vector<double>& v);

}  // namespace agents
