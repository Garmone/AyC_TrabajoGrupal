#include "agents/agents.hpp"

namespace agents {

namespace {

std::vector<double> draw(std::size_t count, double a, double b, common::Rng& rng) {
    std::vector<double> v(count);
    for (auto& value : v) {
        value = rng.uniform(a, b);
    }
    return v;
}

}  // namespace

State random_initial_state(const Params& p, common::Rng& rng) {
    State s;
    s.r_x = draw(p.n, p.r_min, p.r_max, rng);
    s.r_y = draw(p.m, p.r_min, p.r_max, rng);
    s.x = draw(p.n, p.init_min, p.init_max, rng);
    s.y = draw(p.m, p.init_min, p.init_max, rng);
    return s;
}

}  // namespace agents
