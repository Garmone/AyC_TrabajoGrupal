#pragma once

#include <cmath>
#include <cstdlib>
#include <iostream>

// Minimal test helpers, so the tests need no external framework.
inline int check_failures = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK(" #cond ") failed\n"; \
            ++check_failures;                                                          \
        }                                                                              \
    } while (0)

#define CHECK_NEAR(a, b, tol)                                                           \
    do {                                                                                \
        const double check_a_ = (a), check_b_ = (b);                                    \
        if (!(std::abs(check_a_ - check_b_) <= (tol))) {                                \
            std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK_NEAR(" #a ", " #b ") " \
                      << check_a_ << " vs " << check_b_ << '\n';                        \
            ++check_failures;                                                           \
        }                                                                               \
    } while (0)

inline int check_result() {
    if (check_failures) {
        std::cerr << check_failures << " check(s) failed\n";
    }
    return check_failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
