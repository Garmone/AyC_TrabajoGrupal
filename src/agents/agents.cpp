#include "agents/agents.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "common/timer.hpp"

namespace agents {

namespace {

std::vector<double> draw(std::size_t count, double a, double b, common::Rng& rng) {
    std::vector<double> v(count);
    for (auto& value : v) {
        value = rng.uniform(a, b);
    }
    return v;
}

// Logistic growth + synergy from the other set - competition with the rest of the set.
// own_total and other_total are the sums of the productions of each set.
void set_derivatives(const std::vector<double>& r, const std::vector<double>& z, double k, double s,
                     double c, double own_total, double other_total, std::size_t other_size,
                     std::vector<double>& dz) {
    const double own_others = static_cast<double>(z.size() - 1);
    const double synergy = s * other_total / static_cast<double>(other_size);
    dz.resize(z.size());
    for (std::size_t i = 0; i < z.size(); ++i) {
        const double growth = r[i] * z[i] * (1.0 - z[i] / k);
        const double competition = c * z[i] * (own_total - z[i]) / own_others;
        dz[i] = growth + synergy - competition;
    }
}

double total(const std::vector<double>& v) {
    double sum = 0.0;
    for (const double value : v) {
        sum += value;
    }
    return sum;
}

// Records negatives and the minimum, and returns why the run must stop ("" if it need not).
std::string check(const Params& p, const State& s, double t, RunResult& result) {
    for (const auto* set : {&s.x, &s.y}) {
        for (const double value : *set) {
            if (!std::isfinite(value)) {
                return "non_finite";
            }
            if (std::abs(value) > p.abort_above) {
                return "too_large";
            }
            if (value < result.min_production) {
                result.min_production = value;
            }
            if (value < 0.0 && std::isnan(result.first_negative_t)) {
                result.first_negative_t = t;
            }
        }
    }
    return "";
}

}  // namespace

void validate(const Params& p) {
    if (p.n < 2 || p.m < 2) {
        throw std::invalid_argument("n and m must be at least 2");
    }
    if (!(p.dt > 0.0) || !(p.t_end >= 0.0)) {
        throw std::invalid_argument("dt must be > 0 and t_end >= 0");
    }
    if (!(p.k_x > 0.0) || !(p.k_y > 0.0)) {
        throw std::invalid_argument("k_x and k_y must be > 0");
    }
    if (p.interaction == Interaction::contacts) {
        throw std::invalid_argument("interaction contacts is not implemented yet");
    }
}

State random_initial_state(const Params& p, common::Rng& rng) {
    State s;
    s.r_x = draw(p.n, p.r_min, p.r_max, rng);
    s.r_y = draw(p.m, p.r_min, p.r_max, rng);
    s.x = draw(p.n, p.init_min, p.init_max, rng);
    s.y = draw(p.m, p.init_min, p.init_max, rng);
    return s;
}

void derivatives(const Params& p, const State& s, std::vector<double>& dx,
                 std::vector<double>& dy) {
    const double total_x = total(s.x);
    const double total_y = total(s.y);
    set_derivatives(s.r_x, s.x, p.k_x, p.s_x, p.c_x, total_x, total_y, s.y.size(), dx);
    set_derivatives(s.r_y, s.y, p.k_y, p.s_y, p.c_y, total_y, total_x, s.x.size(), dy);
}

void euler_step(const Params& p, State& s, Scratch& scratch) {
    derivatives(p, s, scratch.dx, scratch.dy);
    for (std::size_t i = 0; i < s.x.size(); ++i) {
        s.x[i] += p.dt * scratch.dx[i];
    }
    for (std::size_t j = 0; j < s.y.size(); ++j) {
        s.y[j] += p.dt * scratch.dy[j];
    }
}

RunResult integrate(const Params& p, State& s, double sample_every, const SampleFn& sample) {
    validate(p);
    RunResult result;
    Scratch scratch;
    const auto steps = static_cast<std::size_t>(std::llround(p.t_end / p.dt));
    std::size_t samples_taken = 0;
    const common::Stopwatch clock;

    for (std::size_t k = 0;; ++k) {
        const double t = static_cast<double>(k) * p.dt;
        result.steps = k;
        result.t_final = t;

        result.reason = check(p, s, t, result);
        if (!result.reason.empty()) {
            result.aborted = true;
            if (sample_every > 0.0) {
                sample(t, s);
            }
            break;
        }

        // k dt can land just below a multiple of sample_every (0.1 * 3 < 0.3), so allow
        // a tiny tolerance: the actual t is written next to every sample anyway.
        const double tolerance = 1e-9 * p.dt;
        const double next_sample = static_cast<double>(samples_taken) * sample_every;
        if (sample_every > 0.0 && t >= next_sample - tolerance) {
            sample(t, s);
            // Skip every target already passed, in case dt > sample_every.
            while (static_cast<double>(samples_taken) * sample_every <= t + tolerance) {
                ++samples_taken;
            }
        }

        if (k == steps) {
            break;
        }
        euler_step(p, s, scratch);
    }

    result.wall_seconds = clock.seconds();
    return result;
}

SetStats set_stats(const std::vector<double>& v) {
    SetStats stats{0.0, 0.0, v.at(0), v.at(0), 0};
    for (const double value : v) {
        stats.mean += value;
        stats.min = std::min(stats.min, value);
        stats.max = std::max(stats.max, value);
        stats.negatives += value < 0.0 ? 1 : 0;
    }
    stats.mean /= static_cast<double>(v.size());
    double squares = 0.0;
    for (const double value : v) {
        squares += (value - stats.mean) * (value - stats.mean);
    }
    stats.sd = std::sqrt(squares / static_cast<double>(v.size()));
    return stats;
}

}  // namespace agents
