#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

#include "agents/agents.hpp"
#include "check.hpp"
#include "common/rng.hpp"

namespace {

agents::Params small_params() {
    agents::Params p;
    p.n = 7;
    p.m = 5;
    return p;
}

void initial_state_has_reference_shape_and_ranges() {
    const agents::Params p;
    common::Rng rng(7);
    const auto s = agents::random_initial_state(p, rng);
    CHECK(s.r_x.size() == p.n && s.x.size() == p.n);
    CHECK(s.r_y.size() == p.m && s.y.size() == p.m);
    for (std::size_t i = 0; i < p.n; ++i) {
        CHECK(s.r_x[i] >= 0.1 && s.r_x[i] < 0.2);
        CHECK(s.x[i] >= 0.5 && s.x[i] < 1.5);
    }
}

void same_seed_same_agents() {
    const agents::Params p;
    common::Rng a(7), b(7);
    const auto s1 = agents::random_initial_state(p, a);
    const auto s2 = agents::random_initial_state(p, b);
    CHECK(s1.x == s2.x && s1.y == s2.y && s1.r_x == s2.r_x && s1.r_y == s2.r_y);
}

// Largest |x - z(t)| over every agent and sample, with z the exact logistic solution.
double logistic_error(double dt) {
    auto p = small_params();
    p.s_x = p.s_y = p.c_x = p.c_y = 0.0;
    p.dt = dt;
    p.t_end = 50.0;
    common::Rng rng(11);
    auto s = agents::random_initial_state(p, rng);
    const auto initial = s;
    double error = 0.0;
    const auto exact = [](double r, double k, double z0, double t) {
        return k / (1.0 + (k / z0 - 1.0) * std::exp(-r * t));
    };
    agents::integrate(p, {}, s, 1.0, [&](double t, const agents::State& now) {
        for (std::size_t i = 0; i < p.n; ++i) {
            const double z = exact(initial.r_x[i], p.k_x, initial.x[i], t);
            error = std::max(error, std::abs(now.x[i] - z));
        }
    });
    return error;
}

void euler_converges_to_logistic_with_order_one() {
    const double coarse = logistic_error(0.05);
    const double fine = logistic_error(0.025);
    CHECK(coarse < 0.05);
    CHECK(coarse / fine > 1.8 && coarse / fine < 2.2);
}

void zero_production_grows_by_synergy() {
    const auto p = small_params();
    common::Rng rng(3);
    auto s = agents::random_initial_state(p, rng);
    s.x[2] = 0.0;
    std::vector<double> dx, dy;
    agents::derivatives(p, {}, s, dx, dy);
    double mean_y = 0.0;
    for (const double y : s.y) {
        mean_y += y / static_cast<double>(p.m);
    }
    CHECK_NEAR(dx[2], p.s_x * mean_y, 1e-15);
}

// The global model written as in the assignment, summing over every other agent.
void direct_derivatives(const agents::Params& p, const agents::State& s, std::vector<double>& dx,
                        std::vector<double>& dy) {
    const double n = static_cast<double>(p.n), m = static_cast<double>(p.m);
    const bool additive = p.competition == agents::Competition::additive;
    dx.assign(p.n, 0.0);
    dy.assign(p.m, 0.0);
    for (std::size_t i = 0; i < p.n; ++i) {
        double synergy = 0.0, competition = 0.0;
        for (std::size_t j = 0; j < p.m; ++j) {
            synergy += s.y[j];
        }
        for (std::size_t u = 0; u < p.n; ++u) {
            competition += u != i ? s.x[u] : 0.0;
        }
        dx[i] = s.r_x[i] * s.x[i] * (1 - s.x[i] / p.k_x) + p.s_x / m * synergy -
                p.c_x * (additive ? 1.0 : s.x[i]) / (n - 1) * competition;
    }
    for (std::size_t j = 0; j < p.m; ++j) {
        double synergy = 0.0, competition = 0.0;
        for (std::size_t i = 0; i < p.n; ++i) {
            synergy += s.x[i];
        }
        for (std::size_t v = 0; v < p.m; ++v) {
            competition += v != j ? s.y[v] : 0.0;
        }
        dy[j] = s.r_y[j] * s.y[j] * (1 - s.y[j] / p.k_y) + p.s_y / n * synergy -
                p.c_y * (additive ? 1.0 : s.y[j]) / (m - 1) * competition;
    }
}

void totals_match_direct_sums() {
    for (const auto competition :
         {agents::Competition::multiplicative, agents::Competition::additive}) {
        auto p = small_params();
        p.s_x = 0.3;
        p.s_y = 0.1;
        p.c_x = 0.2;
        p.c_y = 0.4;
        p.competition = competition;
        common::Rng rng(5);
        const auto s = agents::random_initial_state(p, rng);
        std::vector<double> dx, dy, direct_dx, direct_dy;
        agents::derivatives(p, {}, s, dx, dy);
        direct_derivatives(p, s, direct_dx, direct_dy);
        for (std::size_t i = 0; i < p.n; ++i) {
            CHECK_NEAR(dx[i], direct_dx[i], 1e-12);
        }
        for (std::size_t j = 0; j < p.m; ++j) {
            CHECK_NEAR(dy[j], direct_dy[j], 1e-12);
        }
    }
}

// Additive competition does not vanish at x_i = 0: dx_i/dt = s mean(Y) - c mean(other X).
void additive_competition_at_zero_production() {
    auto p = small_params();
    p.competition = agents::Competition::additive;
    common::Rng rng(3);
    auto s = agents::random_initial_state(p, rng);
    s.x[2] = 0.0;
    std::vector<double> dx, dy;
    agents::derivatives(p, {}, s, dx, dy);
    double mean_y = 0.0, mean_others = 0.0;
    for (const double y : s.y) {
        mean_y += y / static_cast<double>(p.m);
    }
    for (std::size_t u = 0; u < p.n; ++u) {
        mean_others += u != 2 ? s.x[u] / static_cast<double>(p.n - 1) : 0.0;
    }
    CHECK_NEAR(dx[2], p.s_x * mean_y - p.c_x * mean_others, 1e-15);
}

// The configuration of H3: n = m = 2, s = 0, c = 1, x(0) = (0.1, 5). With a small step,
// the multiplicative model keeps x_1 positive and the additive one takes it below zero.
void only_additive_competition_crosses_zero() {
    agents::Params p;
    p.n = p.m = 2;
    p.s_x = p.s_y = 0.0;
    p.c_x = p.c_y = 1.0;
    p.dt = 0.0125;
    p.t_end = 1.0;  // past zero, the additive x_1 runs away: the logistic term grows as x_1^2
    for (const auto competition :
         {agents::Competition::multiplicative, agents::Competition::additive}) {
        p.competition = competition;
        common::Rng rng(2026);
        auto s = agents::random_initial_state(p, rng);
        s.x = {0.1, 5.0};
        s.y = {0.1, 5.0};
        const auto result = agents::integrate(p, {}, s, 0.0, nullptr);
        CHECK(!result.aborted);
        if (competition == agents::Competition::multiplicative) {
            CHECK(std::isnan(result.first_negative_t) && s.x[0] > 0.0);
        } else {
            CHECK(result.first_negative_t > 0.0 && result.first_negative_t < 0.1);
        }
    }
}

// With X and Y identical, an update in place (Y computed from the new X) would make
// them drift apart. Computing every derivative first keeps them exactly equal.
void step_uses_only_the_previous_state() {
    agents::Params p;
    p.n = p.m = 6;
    p.t_end = 20.0;
    common::Rng rng(9);
    auto s = agents::random_initial_state(p, rng);
    s.r_y = s.r_x;
    s.y = s.x;
    const auto result = agents::integrate(p, {}, s, 0.0, nullptr);
    CHECK(!result.aborted && result.steps == 400);
    CHECK(s.x == s.y);
}

// With K this large the logistic term no longer caps growth, and synergy feeds both
// sets until they pass abort_above.
void large_synergy_aborts() {
    auto p = small_params();
    p.k_x = p.k_y = 1e9;
    p.s_x = p.s_y = 1.0;
    p.c_x = p.c_y = 0.0;
    common::Rng rng(1);
    auto s = agents::random_initial_state(p, rng);
    const auto result = agents::integrate(p, {}, s, 0.0, nullptr);
    CHECK(result.aborted && result.reason == "too_large");
    CHECK(result.t_final > 0.0 && result.t_final < p.t_end);
}

void non_finite_value_aborts() {
    const auto p = small_params();
    common::Rng rng(1);
    auto s = agents::random_initial_state(p, rng);
    s.y[1] = std::numeric_limits<double>::quiet_NaN();
    const auto result = agents::integrate(p, {}, s, 0.0, nullptr);
    CHECK(result.aborted && result.reason == "non_finite" && result.steps == 0);
}

// One large step with strong competition overshoots below zero. The negatives must be
// reported and left as they are.
void negatives_are_reported_not_clamped() {
    auto p = small_params();
    p.s_x = p.s_y = 0.0;
    p.c_x = p.c_y = 5.0;
    p.dt = 1.0;
    p.t_end = 1.0;
    common::Rng rng(2);
    auto s = agents::random_initial_state(p, rng);
    const auto result = agents::integrate(p, {}, s, 0.0, nullptr);
    CHECK(!result.aborted);
    CHECK(result.first_negative_t == 1.0 && result.min_production < 0.0);
    CHECK(*std::min_element(s.x.begin(), s.x.end()) == result.min_production ||
          *std::min_element(s.y.begin(), s.y.end()) == result.min_production);
}

void samples_land_on_requested_times() {
    auto p = small_params();
    p.dt = 0.1;
    p.t_end = 2.0;
    common::Rng rng(4);
    auto s = agents::random_initial_state(p, rng);
    std::vector<double> times;
    agents::integrate(p, {}, s, 0.5, [&](double t, const agents::State&) { times.push_back(t); });
    CHECK(times.size() == 5);
    for (std::size_t k = 0; k < times.size(); ++k) {
        CHECK_NEAR(times[k], 0.5 * static_cast<double>(k), 1e-12);
    }
}

void set_stats_of_known_values() {
    const auto stats = agents::set_stats({-1.0, 1.0, 3.0, 5.0});
    CHECK(stats.mean == 2.0 && stats.min == -1.0 && stats.max == 5.0 && stats.negatives == 1);
    CHECK_NEAR(stats.sd, std::sqrt(5.0), 1e-15);
}

// Contact matrices (section 2.2) ------------------------------------------------------

agents::Contacts contacts_for(const agents::Params& p, std::uint64_t seed) {
    common::Rng rng(seed);
    return agents::draw_contacts(p, rng);
}

void contact_matrices_are_symmetric_with_zero_diagonal() {
    auto p = small_params();
    p.p = 0.5;
    const auto c = contacts_for(p, 21);
    CHECK(c.a.size() == p.n * p.n && c.b.size() == p.m * p.m && c.d.size() == p.n * p.m);
    for (std::size_t i = 0; i < p.n; ++i) {
        CHECK(c.a[i * p.n + i] == 0);
        for (std::size_t u = 0; u < p.n; ++u) {
            CHECK(c.a[i * p.n + u] == c.a[u * p.n + i]);
        }
    }
    for (std::size_t j = 0; j < p.m; ++j) {
        CHECK(c.b[j * p.m + j] == 0);
        for (std::size_t v = 0; v < p.m; ++v) {
            CHECK(c.b[j * p.m + v] == c.b[v * p.m + j]);
        }
    }
}

void contact_density_is_close_to_p() {
    agents::Params p;
    p.n = p.m = 200;
    p.p = 0.3;
    const auto c = contacts_for(p, 22);
    const auto density = [](const std::vector<std::uint8_t>& v, double possible) {
        return static_cast<double>(std::count(v.begin(), v.end(), 1)) / possible;
    };
    const double pairs = 200.0 * 199.0;  // ordered pairs off the diagonal
    // Standard deviation of each density is about 0.003, so 0.02 never fails by chance.
    CHECK_NEAR(density(c.a, pairs), 0.3, 0.02);
    CHECK_NEAR(density(c.b, pairs), 0.3, 0.02);
    CHECK_NEAR(density(c.d, 200.0 * 200.0), 0.3, 0.02);
}

void same_matrix_seed_same_contacts() {
    const auto p = small_params();
    const auto c1 = contacts_for(p, 23), c2 = contacts_for(p, 23), c3 = contacts_for(p, 24);
    CHECK(c1.a == c2.a && c1.b == c2.b && c1.d == c2.d);
    CHECK(c1.a != c3.a || c1.b != c3.b || c1.d != c3.d);
}

// ADR-0004: every contact is drawn whatever p is, so a larger p only adds contacts.
void larger_p_keeps_every_contact() {
    auto low = small_params(), high = small_params();
    low.p = 0.3;
    high.p = 0.6;
    const auto c_low = contacts_for(low, 25), c_high = contacts_for(high, 25);
    for (std::size_t k = 0; k < c_low.d.size(); ++k) {
        CHECK(c_low.d[k] <= c_high.d[k]);
    }
    for (std::size_t k = 0; k < c_low.a.size(); ++k) {
        CHECK(c_low.a[k] <= c_high.a[k]);
    }
    for (std::size_t k = 0; k < c_low.b.size(); ++k) {
        CHECK(c_low.b[k] <= c_high.b[k]);
    }
}

// The model with contacts written as in the assignment, entry by entry.
void direct_contacts_derivatives(const agents::Params& p, const agents::Contacts& c,
                                 const agents::State& s, std::vector<double>& dx,
                                 std::vector<double>& dy) {
    const double n = static_cast<double>(p.n), m = static_cast<double>(p.m);
    const double syn_x = p.normalise ? p.p * m : 1.0, comp_x = p.normalise ? p.p * (n - 1) : 1.0;
    const double syn_y = p.normalise ? p.p * n : 1.0, comp_y = p.normalise ? p.p * (m - 1) : 1.0;
    const bool additive = p.competition == agents::Competition::additive;
    dx.assign(p.n, 0.0);
    dy.assign(p.m, 0.0);
    for (std::size_t i = 0; i < p.n; ++i) {
        double synergy = 0.0, competition = 0.0;
        for (std::size_t j = 0; j < p.m; ++j) {
            synergy += c.d[i * p.m + j] * s.y[j];  // D_ij y_j
        }
        for (std::size_t u = 0; u < p.n; ++u) {
            competition += u != i ? c.a[i * p.n + u] * s.x[u] : 0.0;  // A_iu x_u
        }
        dx[i] = s.r_x[i] * s.x[i] * (1 - s.x[i] / p.k_x) + p.s_x / syn_x * synergy -
                p.c_x * (additive ? 1.0 : s.x[i]) / comp_x * competition;
    }
    for (std::size_t j = 0; j < p.m; ++j) {
        double synergy = 0.0, competition = 0.0;
        for (std::size_t i = 0; i < p.n; ++i) {
            synergy += c.d[i * p.m + j] * s.x[i];  // D_ij x_i: Y uses the columns of D
        }
        for (std::size_t v = 0; v < p.m; ++v) {
            competition += v != j ? c.b[j * p.m + v] * s.y[v] : 0.0;  // B_jv y_v
        }
        dy[j] = s.r_y[j] * s.y[j] * (1 - s.y[j] / p.k_y) + p.s_y / syn_y * synergy -
                p.c_y * (additive ? 1.0 : s.y[j]) / comp_y * competition;
    }
}

void contacts_match_direct_sums() {
    for (const bool additive : {false, true}) {
        for (const bool normalise : {true, false}) {
            auto p = small_params();
            p.interaction = agents::Interaction::contacts;
            p.normalise = normalise;
            p.competition =
                additive ? agents::Competition::additive : agents::Competition::multiplicative;
            p.p = 0.5;
            p.s_x = 0.3;
            p.s_y = 0.1;
            p.c_x = 0.2;
            p.c_y = 0.4;
            common::Rng rng(26);
            const auto s = agents::random_initial_state(p, rng);
            const auto c = contacts_for(p, 27);
            std::vector<double> dx, dy, direct_dx, direct_dy;
            agents::derivatives(p, c, s, dx, dy);
            direct_contacts_derivatives(p, c, s, direct_dx, direct_dy);
            for (std::size_t i = 0; i < p.n; ++i) {
                CHECK_NEAR(dx[i], direct_dx[i], 1e-12);
            }
            for (std::size_t j = 0; j < p.m; ++j) {
                CHECK_NEAR(dy[j], direct_dy[j], 1e-12);
            }
        }
    }
}

double max_relative_difference(const std::vector<double>& a, const std::vector<double>& b) {
    double worst = 0.0;
    for (std::size_t k = 0; k < a.size(); ++k) {
        worst = std::max(worst, std::abs(a[k] - b[k]) / std::abs(b[k]));
    }
    return worst;
}

// Section 2.2: p = 1 gives every contact, and the model with contacts becomes the global
// model. The two code paths add in a different order, so they agree up to rounding.
void p_one_reproduces_global() {
    for (const bool normalise : {true, false}) {
        for (const auto competition :
             {agents::Competition::multiplicative, agents::Competition::additive}) {
            agents::Params global;
            global.normalise = normalise;
            global.competition = competition;
            global.t_end = normalise ? 200.0 : 10.0;
            auto with_contacts = global;
            with_contacts.interaction = agents::Interaction::contacts;
            with_contacts.p = 1.0;
            const auto c = contacts_for(with_contacts, 28);
            CHECK(std::count(c.d.begin(), c.d.end(), 1) == static_cast<long>(c.d.size()));

            common::Rng rng_global(29), rng_contacts(29);
            auto s_global = agents::random_initial_state(global, rng_global);
            auto s_contacts = agents::random_initial_state(with_contacts, rng_contacts);
            const auto r_global = agents::integrate(global, {}, s_global, 0.0, nullptr);
            const auto r_contacts = agents::integrate(with_contacts, c, s_contacts, 0.0, nullptr);
            CHECK(!r_global.aborted && !r_contacts.aborted);
            CHECK(max_relative_difference(s_contacts.x, s_global.x) < 1e-12);
            CHECK(max_relative_difference(s_contacts.y, s_global.y) < 1e-12);
        }
    }
}

void contacts_need_matching_matrices() {
    auto p = small_params();
    p.interaction = agents::Interaction::contacts;
    common::Rng rng(30);
    auto s = agents::random_initial_state(p, rng);
    bool threw = false;
    try {
        agents::integrate(p, {}, s, 0.0, nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

bool rejected(const agents::Params& p) {
    try {
        agents::validate(p);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void t_end_must_be_a_multiple_of_dt() {
    auto p = small_params();
    CHECK(!rejected(p));  // reference: T = 200, dt = 0.05
    p.t_end = 10.0;
    p.dt = 0.00625;
    CHECK(!rejected(p));
    p.t_end = 0.0;
    CHECK(!rejected(p));
    p.t_end = 1.0;
    p.dt = 0.3;
    CHECK(rejected(p));
    p.t_end = 0.01;  // dt > t_end would run no steps at all
    p.dt = 0.05;
    CHECK(rejected(p));
}

void ranges_and_abort_threshold_are_checked() {
    auto p = small_params();
    p.r_min = p.r_max = 0.15;  // equal ends: every agent gets the same rate
    CHECK(!rejected(p));
    p.r_min = 0.3;
    CHECK(rejected(p));

    p = small_params();
    p.init_min = 2.0;
    p.init_max = 1.0;
    CHECK(rejected(p));

    p = small_params();
    p.abort_above = 0.0;
    CHECK(rejected(p));
    p.abort_above = std::numeric_limits<double>::quiet_NaN();
    CHECK(rejected(p));
}

void negative_sample_interval_throws() {
    const auto p = small_params();
    common::Rng rng(31);
    auto s = agents::random_initial_state(p, rng);
    bool threw = false;
    try {
        agents::integrate(p, {}, s, -1.0, [](double, const agents::State&) {});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

}  // namespace

int main() {
    initial_state_has_reference_shape_and_ranges();
    same_seed_same_agents();
    euler_converges_to_logistic_with_order_one();
    zero_production_grows_by_synergy();
    totals_match_direct_sums();
    additive_competition_at_zero_production();
    only_additive_competition_crosses_zero();
    step_uses_only_the_previous_state();
    large_synergy_aborts();
    non_finite_value_aborts();
    negatives_are_reported_not_clamped();
    samples_land_on_requested_times();
    set_stats_of_known_values();
    contact_matrices_are_symmetric_with_zero_diagonal();
    contact_density_is_close_to_p();
    same_matrix_seed_same_contacts();
    larger_p_keeps_every_contact();
    contacts_match_direct_sums();
    p_one_reproduces_global();
    contacts_need_matching_matrices();
    t_end_must_be_a_multiple_of_dt();
    ranges_and_abort_threshold_are_checked();
    negative_sample_interval_throws();
    return check_result();
}
