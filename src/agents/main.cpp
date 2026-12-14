#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

#include "agents/agents.hpp"
#include "common/csv.hpp"
#include "common/rng.hpp"

// Writes the reference initial state for a seed. The Euler integrator, contact
// matrices and the experiments of section 2.4 are still to be implemented.
int main(int argc, char** argv) {
    const std::uint64_t seed = argc > 1 ? std::stoull(argv[1]) : 2026;
    const std::filesystem::path out_dir = argc > 2 ? argv[2] : "data/agents";
    const agents::Params p;

    common::Rng rng(seed);
    const auto s = agents::random_initial_state(p, rng);

    common::CsvWriter csv(out_dir / "initial.csv", {"set", "agent", "r", "production"});
    for (std::size_t i = 0; i < p.n; ++i) {
        csv.row("X", i, s.r_x[i], s.x[i]);
    }
    for (std::size_t j = 0; j < p.m; ++j) {
        csv.row("Y", j, s.r_y[j], s.y[j]);
    }

    std::cout << "seed=" << rng.seed() << " n=" << p.n << " m=" << p.m << "\nwrote "
              << (out_dir / "initial.csv").string() << '\n';
}
