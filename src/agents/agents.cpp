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

// Denominators of the interaction terms: the expected number of contacts of each kind.
struct Norms {
    double synergy_x, competition_x, synergy_y, competition_y;
};

Norms norms(const Params& p) {
    if (!p.normalise) {
        return {1.0, 1.0, 1.0, 1.0};
    }
    const double n = static_cast<double>(p.n), m = static_cast<double>(p.m);
    const double scale = p.interaction == Interaction::contacts ? p.p : 1.0;
    return {scale * m, scale * (n - 1), scale * n, scale * (m - 1)};
}

// One set of the global model (section 2.1): logistic growth + synergy from the whole
// other set - competition with the rest of the own set. own_total and other_total are
// the sums of the productions of each set.
void global_set_derivatives(const std::vector<double>& r, const std::vector<double>& z, double k,
                            double s, double c, bool additive, double own_total, double other_total,
                            double synergy_norm, double competition_norm, std::vector<double>& dz) {
    const double synergy = s * other_total / synergy_norm;
    dz.resize(z.size());
    for (std::size_t i = 0; i < z.size(); ++i) {
        const double growth = r[i] * z[i] * (1.0 - z[i] / k);
        const double own = additive ? 1.0 : z[i];
        const double competition = c * own * (own_total - z[i]) / competition_norm;
        dz[i] = growth + synergy - competition;
    }
}

// The model with contacts (section 2.2), as direct sums over dense matrices.
void contacts_derivatives(const Params& p, const Contacts& contacts, const State& s,
                          std::vector<double>& dx, std::vector<double>& dy) {
    const std::size_t n = s.x.size(), m = s.y.size();
    const Norms norm = norms(p);
    const bool additive = p.competition == Competition::additive;

    // Synergy sums first: (D y)_i into dx and (D^T x)_j into dy, in one pass over D
    // row by row, so D is read in memory order.
    dx.assign(n, 0.0);
    dy.assign(m, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            const double contact = contacts.d[i * m + j];
            dx[i] += contact * s.y[j];
            dy[j] += contact * s.x[i];
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        double competition = 0.0;  // (A x)_i; A has a zero diagonal, so i is not counted
        for (std::size_t u = 0; u < n; ++u) {
            competition += contacts.a[i * n + u] * s.x[u];
        }
        const double growth = s.r_x[i] * s.x[i] * (1.0 - s.x[i] / p.k_x);
        const double own = additive ? 1.0 : s.x[i];
        dx[i] = growth + p.s_x * dx[i] / norm.synergy_x -
                p.c_x * own * competition / norm.competition_x;
    }
    for (std::size_t j = 0; j < m; ++j) {
        double competition = 0.0;  // (B y)_j
        for (std::size_t v = 0; v < m; ++v) {
            competition += contacts.b[j * m + v] * s.y[v];
        }
        const double growth = s.r_y[j] * s.y[j] * (1.0 - s.y[j] / p.k_y);
        const double own = additive ? 1.0 : s.y[j];
        dy[j] = growth + p.s_y * dy[j] / norm.synergy_y -
                p.c_y * own * competition / norm.competition_y;
    }
}

// Draws a symmetric matrix with zero diagonal: one draw per unordered pair (i, u), i < u.
std::vector<std::uint8_t> draw_symmetric(std::size_t size, double p, common::Rng& rng) {
    std::vector<std::uint8_t> matrix(size * size, 0);
    for (std::size_t i = 0; i < size; ++i) {
        for (std::size_t u = i + 1; u < size; ++u) {
            const std::uint8_t contact = rng.bernoulli(p) ? 1 : 0;
            matrix[i * size + u] = contact;
            matrix[u * size + i] = contact;
        }
    }
    return matrix;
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
    // Otherwise the run would stop short of t_end (t_end = 1, dt = 0.3 ends at t = 0.9).
    const double ratio = p.t_end / p.dt;
    if (std::abs(ratio - std::round(ratio)) > 1e-9 * std::max(1.0, ratio)) {
        throw std::invalid_argument("t_end must be a whole multiple of dt");
    }
    if (!(p.k_x > 0.0) || !(p.k_y > 0.0)) {
        throw std::invalid_argument("k_x and k_y must be > 0");
    }
    if (!(p.r_min <= p.r_max) || !(p.init_min <= p.init_max)) {
        throw std::invalid_argument("r_min must be <= r_max and init_min <= init_max");
    }
    if (!(p.abort_above > 0.0)) {
        throw std::invalid_argument("abort_above must be > 0");
    }
    if (p.interaction == Interaction::contacts && !(p.p > 0.0 && p.p <= 1.0)) {
        throw std::invalid_argument("p must be in (0, 1] with interaction contacts");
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

Contacts draw_contacts(const Params& p, common::Rng& matrix_rng) {
    Contacts contacts;
    contacts.a = draw_symmetric(p.n, p.p, matrix_rng);
    contacts.b = draw_symmetric(p.m, p.p, matrix_rng);
    contacts.d.assign(p.n * p.m, 0);
    for (auto& contact : contacts.d) {
        contact = matrix_rng.bernoulli(p.p) ? 1 : 0;
    }
    return contacts;
}

void derivatives(const Params& p, const Contacts& contacts, const State& s, std::vector<double>& dx,
                 std::vector<double>& dy) {
    if (p.interaction == Interaction::contacts) {
        contacts_derivatives(p, contacts, s, dx, dy);
        return;
    }
    const Norms norm = norms(p);
    const double total_x = total(s.x);
    const double total_y = total(s.y);
    const bool additive = p.competition == Competition::additive;
    global_set_derivatives(s.r_x, s.x, p.k_x, p.s_x, p.c_x, additive, total_x, total_y,
                           norm.synergy_x, norm.competition_x, dx);
    global_set_derivatives(s.r_y, s.y, p.k_y, p.s_y, p.c_y, additive, total_y, total_x,
                           norm.synergy_y, norm.competition_y, dy);
}

void euler_step(const Params& p, const Contacts& contacts, State& s, Scratch& scratch) {
    derivatives(p, contacts, s, scratch.dx, scratch.dy);
    for (std::size_t i = 0; i < s.x.size(); ++i) {
        s.x[i] += p.dt * scratch.dx[i];
    }
    for (std::size_t j = 0; j < s.y.size(); ++j) {
        s.y[j] += p.dt * scratch.dy[j];
    }
}

RunResult integrate(const Params& p, const Contacts& contacts, State& s, double sample_every,
                    const SampleFn& sample) {
    validate(p);
    const bool sizes_match = contacts.a.size() == p.n * p.n && contacts.b.size() == p.m * p.m &&
                             contacts.d.size() == p.n * p.m;
    if (p.interaction == Interaction::contacts && !sizes_match) {
        throw std::invalid_argument("contact matrices do not match n and m");
    }
    if (s.x.size() != p.n || s.y.size() != p.m) {
        throw std::invalid_argument("state does not match n and m");
    }
    if (!(sample_every >= 0.0)) {
        throw std::invalid_argument("sample_every must be >= 0");
    }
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
        euler_step(p, contacts, s, scratch);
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
