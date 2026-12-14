#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "check.hpp"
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

}  // namespace

int main() {
    engine_matches_standard();
    rng_is_reproducible_and_in_range();
    csv_round_trip();
    return check_result();
}
