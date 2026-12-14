#include "diffusion/diffusion.hpp"

#include <cmath>
#include <stdexcept>

namespace diffusion {

std::size_t Params::intervals() const {
    const double n = length / dx;
    const double rounded = std::round(n);
    if (rounded < 1.0 || std::abs(n - rounded) > 1e-9 * n) {
        throw std::invalid_argument("length must be a positive multiple of dx");
    }
    return static_cast<std::size_t>(rounded);
}

std::vector<double> initial_condition(const Params& p) {
    std::vector<double> u(p.nodes(), 0.0);
    const double centre = p.length / 2.0;
    for (std::size_t i = 0; i < u.size(); ++i) {
        if (std::abs(p.x(i) - centre) <= 1.0) {
            u[i] = 100.0;
        }
    }
    return u;
}

double trapezoid(const std::vector<double>& u, double dx) {
    if (u.size() < 2) {
        return 0.0;
    }
    double sum = 0.5 * (u.front() + u.back());
    for (std::size_t i = 1; i + 1 < u.size(); ++i) {
        sum += u[i];
    }
    return sum * dx;
}

}  // namespace diffusion
