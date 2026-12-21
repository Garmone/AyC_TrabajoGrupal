#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>

#include "check.hpp"
#include "common/args.hpp"
#include "common/csv.hpp"
#include "common/rng.hpp"

namespace {

void engine_matches_standard() {
    // The C++ standard fixes this value ([rand.predef]), so seeds are portable.
    std::mt19937_64 engine;
    engine.discard(9999);
    CHECK(engine() == 9981545732273789042ULL);
}

void rng_is_reproducible_and_in_range() {
    common::Rng a(42), b(42), c(43);
    bool differs = false;
    for (int i = 0; i < 1000; ++i) {
        const double u = a.uniform(0.5, 1.5);
        CHECK(u == b.uniform(0.5, 1.5));
        CHECK(u >= 0.5 && u < 1.5);
        differs = differs || u != c.uniform(0.5, 1.5);
    }
    CHECK(differs);
}

void csv_round_trip() {
    const auto path = std::filesystem::temp_directory_path() / "metodos_test" / "t.csv";
    {
        common::CsvWriter csv(path, {"a", "b"});
        csv.row(1, 0.1);
        const double values[] = {2.0, 3.5};
        csv.row_values(values);
    }
    std::string header, first, second;
    {
        std::ifstream in(path);  // closed before remove_all: Windows locks open files
        std::getline(in, header);
        std::getline(in, first);
        std::getline(in, second);
    }
    CHECK(header == "a,b");
    CHECK(std::stod(first.substr(first.find(',') + 1)) == 0.1);  // full precision kept
    CHECK(second == "2,3.5");
    std::filesystem::remove_all(path.parent_path());
}

template <typename F>
bool throws_invalid_argument(F f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void args_keep_defaults_and_overwrite_given() {
    const char* argv[] = {"prog", "--dt", "0.025", "--n", "50", "--normalise", "false"};
    common::Args args(7, argv);
    double dt = 0.05, t_end = 200.0;
    std::size_t n = 100;
    bool normalise = true;
    std::string out = "data/x";
    args.read("dt", dt, "");
    args.read("t_end", t_end, "");
    args.read("n", n, "");
    args.read("normalise", normalise, "");
    args.read("out", out, "");
    args.finish();
    CHECK(dt == 0.025 && t_end == 200.0 && n == 50 && !normalise && out == "data/x");
    CHECK(!args.help_requested());
}

void args_reject_malformed_input() {
    double d = 0;
    std::size_t n = 0;
    bool b = false;
    CHECK(throws_invalid_argument([&] {
        const char* argv[] = {"prog", "--dt", "0.5x"};
        common::Args(3, argv).read("dt", d, "");
    }));
    CHECK(throws_invalid_argument([&] {
        const char* argv[] = {"prog", "--n", "-3"};
        common::Args(3, argv).read("n", n, "");
    }));
    CHECK(throws_invalid_argument([&] {
        const char* argv[] = {"prog", "--b", "yes"};
        common::Args(3, argv).read("b", b, "");
    }));
    CHECK(throws_invalid_argument([] {
        const char* argv[] = {"prog", "--dt"};
        common::Args(2, argv);
    }));
    CHECK(throws_invalid_argument([] {
        const char* argv[] = {"prog", "0.5"};
        common::Args(2, argv);
    }));
    CHECK(throws_invalid_argument([] {
        const char* argv[] = {"prog", "--dt", "1", "--dt", "2"};
        common::Args(5, argv);
    }));
}

void args_reject_unknown_flags() {
    const char* argv[] = {"prog", "--dtt", "0.1"};
    common::Args args(3, argv);
    double dt = 0.05;
    args.read("dt", dt, "");
    CHECK(throws_invalid_argument([&] { args.finish(); }));
}

void args_values_round_trip_doubles() {
    const char* argv[] = {"prog", "--help"};
    common::Args args(2, argv);
    double third = 1.0 / 3.0;
    std::uint64_t seed = 18446744073709551615ULL;
    args.read("third", third, "");
    args.read("seed", seed, "");
    const auto values = args.values();
    CHECK(args.help_requested());
    CHECK(values.size() == 2 && values[0].first == "third");
    CHECK(std::stod(values[0].second) == third);
    CHECK(values[1].second == "18446744073709551615");
}

}  // namespace

int main() {
    engine_matches_standard();
    rng_is_reproducible_and_in_range();
    csv_round_trip();
    args_keep_defaults_and_overwrite_given();
    args_reject_malformed_input();
    args_reject_unknown_flags();
    args_values_round_trip_doubles();
    return check_result();
}
