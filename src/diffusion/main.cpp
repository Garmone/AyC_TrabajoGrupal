#include <filesystem>
#include <iostream>

#include "common/csv.hpp"
#include "diffusion/diffusion.hpp"

// Writes the reference initial condition. The FTCS solver and the experiments
// of section 1.3 are still to be implemented.
int main(int argc, char** argv) {
    const std::filesystem::path out_dir = argc > 1 ? argv[1] : "data/diffusion";
    const diffusion::Params p;

    const auto u0 = diffusion::initial_condition(p);
    common::CsvWriter csv(out_dir / "initial.csv", {"x", "u"});
    for (std::size_t i = 0; i < u0.size(); ++i) {
        csv.row(p.x(i), u0[i]);
    }

    std::cout << "L=" << p.length << " alpha=" << p.alpha << " dx=" << p.dx
              << " lambda=" << p.lambda << " dt=" << p.dt() << " nodes=" << p.nodes()
              << "\nM_h(0)=" << diffusion::trapezoid(u0, p.dx) << "\nwrote "
              << (out_dir / "initial.csv").string() << '\n';
}
