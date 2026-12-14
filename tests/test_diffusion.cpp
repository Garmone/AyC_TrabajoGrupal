#include <stdexcept>
#include <vector>

#include "check.hpp"
#include "diffusion/diffusion.hpp"

namespace {

void reference_grid() {
    const diffusion::Params p;
    CHECK(p.intervals() == 240);
    CHECK(p.nodes() == 241);
    CHECK_NEAR(p.dt(), 0.1, 1e-15);
}

void rejects_grid_that_does_not_fit() {
    diffusion::Params p;
    p.dx = 0.7;
    bool thrown = false;
    try {
        (void)p.nodes();
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

void initial_condition_and_mass() {
    const diffusion::Params p;
    const auto u = diffusion::initial_condition(p);
    int pulse_nodes = 0;
    for (double v : u) {
        pulse_nodes += v == 100.0;
    }
    CHECK(pulse_nodes == 5);  // x = 59, 59.5, 60, 60.5, 61
    // The exact mass is 200; sampling the pulse on the grid gives 250. This is the
    // discretization error of the initial condition that experiment 1.3.2 asks about.
    CHECK_NEAR(diffusion::trapezoid(u, p.dx), 250.0, 1e-12);
}

void trapezoid_is_exact_for_linear() {
    std::vector<double> u;
    for (int i = 0; i <= 10; ++i) {
        u.push_back(2.0 * i * 0.1 + 1.0);  // 2x + 1 on [0, 1]
    }
    CHECK_NEAR(diffusion::trapezoid(u, 0.1), 2.0, 1e-12);
}

}  // namespace

int main() {
    reference_grid();
    rejects_grid_that_does_not_fit();
    initial_condition_and_mass();
    trapezoid_is_exact_for_linear();
    return check_result();
}
