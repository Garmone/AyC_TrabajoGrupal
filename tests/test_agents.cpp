#include "agents/agents.hpp"
#include "check.hpp"
#include "common/rng.hpp"

namespace {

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

}  // namespace

int main() {
    initial_state_has_reference_shape_and_ranges();
    same_seed_same_agents();
    return check_result();
}
