#pragma once

#include <cstddef>
#include <vector>

// Problem 1: u_t = alpha * u_xx on [0, L], explicit finite differences (FTCS).
namespace diffusion {

enum class Boundary {
    Insulated,  // Neumann: u_x = 0 at both ends
    Absorbing,  // Dirichlet: u = 0 at both ends
};

// Defaults are the assignment's reference configuration (section 1.3).
struct Params {
    double length = 120.0;
    double alpha = 1.0;
    double dx = 0.5;
    double lambda = 0.4;  // alpha * dt / dx^2, stable for 0 < lambda <= 1/2
    Boundary boundary = Boundary::Insulated;

    double dt() const { return lambda * dx * dx / alpha; }
    std::size_t intervals() const;  // N = L / dx
    std::size_t nodes() const { return intervals() + 1; }
    double x(std::size_t i) const { return static_cast<double>(i) * dx; }
};

// u(x, 0) = 100 on |x - L/2| <= 1, 0 elsewhere, sampled at the nodes x_0..x_N.
std::vector<double> initial_condition(const Params& p);

// Composite trapezoidal rule over equally spaced nodes.
double trapezoid(const std::vector<double>& u, double dx);

}  // namespace diffusion
