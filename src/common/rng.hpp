#pragma once

#include <cstdint>
#include <random>

namespace common {

// std::mt19937_64 output is fixed by the standard, but std::uniform_real_distribution
// is not: the same seed gives different numbers on GCC, Clang and MSVC. Rng maps the
// raw engine output to doubles itself, so a seed reproduces a run on any compiler.
class Rng {
public:
    explicit Rng(std::uint64_t seed) : seed_(seed), engine_(seed) {}

    std::uint64_t seed() const { return seed_; }

    // Uniform in [0, 1) from the top 53 bits of one engine draw.
    double uniform() { return static_cast<double>(engine_() >> 11) * 0x1.0p-53; }

    double uniform(double a, double b) { return a + (b - a) * uniform(); }

    bool bernoulli(double p) { return uniform() < p; }

private:
    std::uint64_t seed_;
    std::mt19937_64 engine_;
};

}  // namespace common
