#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "agents/agents.hpp"
#include "common/args.hpp"
#include "common/csv.hpp"
#include "common/rng.hpp"

// One run of Problem 2 per invocation (ADR-0005). Every parameter is a flag; the run
// folder gets params.csv, initial.csv, series.csv, trajectories.csv, final.csv,
// summary.csv and, with contacts, degrees.csv. Run with --help for the list of flags.

#ifndef BUILD_INFO
#define BUILD_INFO "unknown build"
#endif

namespace {

namespace fs = std::filesystem;

std::string compiler_info() {
#if defined(__clang__)
    std::string info = "clang " __VERSION__ " " BUILD_INFO;
#elif defined(__GNUC__)
    std::string info = "gcc " __VERSION__ " " BUILD_INFO;
#else
    std::string info = "unknown compiler " BUILD_INFO;
#endif
    std::replace(info.begin(), info.end(), ',', ';');  // keep summary.csv two columns wide
    return info;
}

agents::Interaction parse_interaction(const std::string& text) {
    if (text == "global") {
        return agents::Interaction::global;
    }
    if (text == "contacts") {
        return agents::Interaction::contacts;
    }
    throw std::invalid_argument("--interaction must be global or contacts, got '" + text + "'");
}

agents::Competition parse_competition(const std::string& text) {
    if (text == "multiplicative") {
        return agents::Competition::multiplicative;
    }
    if (text == "additive") {
        return agents::Competition::additive;
    }
    throw std::invalid_argument("--competition must be multiplicative or additive, got '" + text +
                                "'");
}

// "" (keep the drawn values), or one comma-separated production per agent of the set.
std::vector<double> parse_productions(const std::string& flag, const std::string& text,
                                      std::size_t count) {
    std::vector<double> values;
    if (text.empty()) {
        return values;
    }
    std::stringstream in(text);
    std::string item;
    while (std::getline(in, item, ',')) {
        double value = 0.0;
        const char* end = item.data() + item.size();
        const auto [ptr, ec] = std::from_chars(item.data(), end, value);
        if (ec != std::errc{} || ptr != end || item.empty() || !std::isfinite(value)) {
            throw std::invalid_argument("--" + flag + ": invalid production '" + item + "'");
        }
        values.push_back(value);
    }
    if (values.size() != count) {
        throw std::invalid_argument("--" + flag + ": " + std::to_string(values.size()) +
                                    " values for a set of " + std::to_string(count));
    }
    return values;
}

// "0,1,...", the indices of the first min(count, limit) agents.
std::string first_agents(std::size_t count, std::size_t limit) {
    std::string text;
    for (std::size_t i = 0; i < std::min(count, limit); ++i) {
        text += (i == 0 ? "" : ",") + std::to_string(i);
    }
    return text;
}

// "all", or a comma-separated list of agent indices tracked in both sets. Every index
// must exist in the set: a silently dropped one would leave trajectories.csv short.
std::vector<std::size_t> parse_track(const std::string& text, std::size_t count) {
    std::vector<std::size_t> indices;
    if (text == "all") {
        for (std::size_t i = 0; i < count; ++i) {
            indices.push_back(i);
        }
        return indices;
    }
    std::stringstream in(text);
    std::string item;
    while (std::getline(in, item, ',')) {
        std::size_t index = 0;
        const char* end = item.data() + item.size();
        const auto [ptr, ec] = std::from_chars(item.data(), end, index);
        if (ec != std::errc{} || ptr != end || item.empty()) {
            throw std::invalid_argument("--track: invalid agent index '" + item + "'");
        }
        if (index >= count) {
            throw std::invalid_argument("--track: agent " + item + " out of range for a set of " +
                                        std::to_string(count));
        }
        indices.push_back(index);
    }
    return indices;
}

// Number of contacts of every agent: within its own set (row sums of A or B) and with
// the other set (row sums of D for X, column sums for Y).
void write_degrees(const fs::path& path, const agents::Params& p, const agents::Contacts& c) {
    std::vector<std::size_t> same_x(p.n, 0), other_x(p.n, 0), same_y(p.m, 0), other_y(p.m, 0);
    for (std::size_t i = 0; i < p.n; ++i) {
        for (std::size_t u = 0; u < p.n; ++u) {
            same_x[i] += c.a[i * p.n + u];
        }
        for (std::size_t j = 0; j < p.m; ++j) {
            other_x[i] += c.d[i * p.m + j];
            other_y[j] += c.d[i * p.m + j];
        }
    }
    for (std::size_t j = 0; j < p.m; ++j) {
        for (std::size_t v = 0; v < p.m; ++v) {
            same_y[j] += c.b[j * p.m + v];
        }
    }
    common::CsvWriter csv(path, {"set", "agent", "same_set", "other_set"});
    for (std::size_t i = 0; i < p.n; ++i) {
        csv.row("X", i, same_x[i], other_x[i]);
    }
    for (std::size_t j = 0; j < p.m; ++j) {
        csv.row("Y", j, same_y[j], other_y[j]);
    }
}

void write_state(const fs::path& path, const agents::State& s) {
    common::CsvWriter csv(path, {"set", "agent", "r", "production"});
    for (std::size_t i = 0; i < s.x.size(); ++i) {
        csv.row("X", i, s.r_x[i], s.x[i]);
    }
    for (std::size_t j = 0; j < s.y.size(); ++j) {
        csv.row("Y", j, s.r_y[j], s.y[j]);
    }
}

int run(int argc, char** argv) {
    common::Args args(argc, argv);
    agents::Params p;
    std::uint64_t seed = 2026;
    std::uint64_t matrix_seed = 1;
    std::string interaction = "global";
    std::string competition = "multiplicative";
    std::string x0, y0;
    std::string out = "data/agents";
    double series_every = 1.0;

    args.read("n", p.n, "agents in X");
    args.read("m", p.m, "agents in Y");
    args.read("k_x", p.k_x, "K, equilibrium production of X without interactions");
    args.read("k_y", p.k_y, "K', the same for Y");
    args.read("s_x", p.s_x, "s, synergy received by X from Y");
    args.read("s_y", p.s_y, "s', synergy received by Y from X");
    args.read("c_x", p.c_x, "c, competition within X");
    args.read("c_y", p.c_y, "c', competition within Y");
    args.read("p", p.p, "contact probability (interaction contacts)");
    args.read("r_min", p.r_min, "growth rates are uniform in [r_min, r_max)");
    args.read("r_max", p.r_max, "see r_min");
    args.read("init_min", p.init_min, "initial productions are uniform in [init_min, init_max)");
    args.read("init_max", p.init_max, "see init_min");
    args.read("dt", p.dt, "Euler time step");
    args.read("t_end", p.t_end, "final time T");
    args.read("abort_above", p.abort_above, "stop when |production| exceeds this");
    args.read("interaction", interaction, "global or contacts (random contact matrices)");
    args.read("competition", competition,
              "multiplicative (c x_i times the others) or additive (without x_i, P2.3)");
    args.read("x0", x0, "initial productions of X, e.g. 0.1,5, instead of the drawn ones");
    args.read("y0", y0, "the same for Y");
    args.read("normalise", p.normalise,
              "divide interaction terms by the expected number of contacts (false for P2.5)");
    args.read("seed", seed, "agent seed: growth rates and initial productions (ADR-0004)");
    args.read("matrix_seed", matrix_seed, "contact matrix seed, unused with global (ADR-0004)");
    args.read("series_every", series_every,
              "time between rows of series.csv and trajectories.csv; 0 writes neither");
    // Default: the first five agents, fewer if a set is smaller (n and m are read above).
    std::string track = first_agents(std::min(p.n, p.m), 5);
    args.read("track", track, "agents written to trajectories.csv: all, or e.g. 0,1,2");
    args.read("out", out, "run folder");

    if (args.help_requested()) {
        std::cout << "Usage: agents [--name value]...\n\n";
        args.print_help(std::cout);
        return 0;
    }
    args.finish();
    p.interaction = parse_interaction(interaction);
    p.competition = parse_competition(competition);
    agents::validate(p);
    // integrate checks this too, but only after the run folder has been written.
    if (!(series_every >= 0.0)) {
        throw std::invalid_argument("--series_every must be >= 0");
    }
    const auto track_x = parse_track(track, p.n);
    const auto track_y = parse_track(track, p.m);
    const auto x0_values = parse_productions("x0", x0, p.n);
    const auto y0_values = parse_productions("y0", y0, p.m);
    const fs::path dir = out;

    {
        common::CsvWriter params(dir / "params.csv", {"key", "value"});
        for (const auto& [name, value] : args.values()) {
            const bool unused = (name == "matrix_seed" || name == "p") &&
                                p.interaction == agents::Interaction::global;
            // Quoted when it holds commas (--track 0,1,2), as CSV readers expect.
            const bool quote = value.find(',') != std::string::npos;
            const bool drawn = (name == "x0" || name == "y0") && value.empty();
            params.row(name, unused  ? "unused"
                             : drawn ? "drawn"
                             : quote ? '"' + value + '"'
                                     : value);
        }
    }

    common::Rng agent_rng(seed);
    auto state = agents::random_initial_state(p, agent_rng);
    // Drawn first in any case, so the growth rates are those of the seed.
    if (!x0_values.empty()) {
        state.x = x0_values;
    }
    if (!y0_values.empty()) {
        state.y = y0_values;
    }
    write_state(dir / "initial.csv", state);

    // Drawn before integrate, so wall_seconds never includes it (P2.5).
    agents::Contacts contacts;
    if (p.interaction == agents::Interaction::contacts) {
        common::Rng matrix_rng(matrix_seed);
        contacts = agents::draw_contacts(p, matrix_rng);
        write_degrees(dir / "degrees.csv", p, contacts);
    }

    std::optional<common::CsvWriter> series, trajectories;
    if (series_every > 0.0) {
        series.emplace(dir / "series.csv", std::vector<std::string>{"t", "set", "mean", "sd", "min",
                                                                    "max", "negatives"});
        trajectories.emplace(dir / "trajectories.csv",
                             std::vector<std::string>{"t", "set", "agent", "production"});
    }
    const auto sample = [&](double t, const agents::State& s) {
        const auto x = agents::set_stats(s.x);
        const auto y = agents::set_stats(s.y);
        series->row(t, "X", x.mean, x.sd, x.min, x.max, x.negatives);
        series->row(t, "Y", y.mean, y.sd, y.min, y.max, y.negatives);
        for (const auto i : track_x) {
            trajectories->row(t, "X", i, s.x[i]);
        }
        for (const auto j : track_y) {
            trajectories->row(t, "Y", j, s.y[j]);
        }
    };

    const auto result = agents::integrate(p, contacts, state, series_every, sample);
    write_state(dir / "final.csv", state);

    {
        common::CsvWriter summary(dir / "summary.csv", {"key", "value"});
        summary.row("status", result.aborted ? "aborted" : "ok");
        summary.row("reason", result.aborted ? result.reason : "none");
        summary.row("steps", result.steps);
        summary.row("t_final", result.t_final);
        summary.row("wall_seconds", result.wall_seconds);
        summary.row("compiler", compiler_info());
        summary.row("first_negative_t", result.first_negative_t);
        summary.row("min_production", result.min_production);
    }

    std::cout << "seed=" << seed << " matrix_seed="
              << (p.interaction == agents::Interaction::global ? "unused"
                                                               : std::to_string(matrix_seed))
              << " n=" << p.n << " m=" << p.m << " dt=" << p.dt << '\n'
              << (result.aborted ? "aborted (" + result.reason + ")" : std::string("ok"))
              << " at t=" << result.t_final << " after " << result.steps << " steps\n"
              << "wrote " << dir.string() << '\n';
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
