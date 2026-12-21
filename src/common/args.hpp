#pragma once

#include <charconv>
#include <concepts>
#include <cstddef>
#include <map>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace common {

// Command-line flags written as `--name value` (ADR-0005). The program calls read() once
// for every flag it knows, then finish(), which rejects any flag that was never read.
// values() lists every flag with the value actually used, defaults included.
class Args {
public:
    Args(int argc, const char* const* argv) {
        for (int i = 1; i < argc; ++i) {
            const std::string token = argv[i];
            if (token == "--help") {
                help_ = true;
                continue;
            }
            if (token.size() < 3 || !token.starts_with("--")) {
                throw std::invalid_argument("expected --name value, got '" + token + "'");
            }
            if (i + 1 >= argc) {
                throw std::invalid_argument(token + " needs a value");
            }
            const std::string name = token.substr(2);
            if (!given_.emplace(name, argv[++i]).second) {
                throw std::invalid_argument(token + " given more than once");
            }
        }
    }

    bool help_requested() const { return help_; }

    // Overwrites value if the flag was given, and records it for values() and --help.
    template <typename T>
    void read(const std::string& name, T& value, const std::string& help) {
        const std::string default_text = to_text(value);
        if (const auto it = given_.find(name); it != given_.end()) {
            if (!parse(it->second, value)) {
                throw std::invalid_argument("--" + name + ": invalid value '" + it->second + "'");
            }
        }
        read_.insert(name);
        flags_.push_back({name, to_text(value), default_text, help});
    }

    // Throws if a flag was given that the program never read (a typo, or an old name).
    void finish() const {
        std::string unknown;
        for (const auto& [name, value] : given_) {
            if (!read_.contains(name)) {
                unknown += (unknown.empty() ? "--" : ", --") + name;
            }
        }
        if (!unknown.empty()) {
            throw std::invalid_argument("unknown flag(s): " + unknown + " (see --help)");
        }
    }

    std::vector<std::pair<std::string, std::string>> values() const {
        std::vector<std::pair<std::string, std::string>> out;
        for (const auto& f : flags_) {
            out.emplace_back(f.name, f.value);
        }
        return out;
    }

    void print_help(std::ostream& out) const {
        for (const auto& f : flags_) {
            out << "  --" << f.name << " (default " << f.default_value << ")\n      " << f.help
                << '\n';
        }
    }

private:
    struct Flag {
        std::string name, value, default_value, help;
    };

    // Numbers must use the whole string: "0.5x" or "" are errors, not 0.5 or 0.
    template <typename T>
    static bool parse(const std::string& text, T& value) {
        if constexpr (std::same_as<T, std::string>) {
            value = text;
            return true;
        } else if constexpr (std::same_as<T, bool>) {
            if (text != "true" && text != "false") {
                return false;
            }
            value = text == "true";
            return true;
        } else {
            T parsed{};
            const char* end = text.data() + text.size();
            const auto [ptr, ec] = std::from_chars(text.data(), end, parsed);
            if (ec != std::errc{} || ptr != end || text.empty()) {
                return false;
            }
            value = parsed;
            return true;
        }
    }

    // Shortest text that reads back as the same value, so params.csv is exact.
    template <typename T>
    static std::string to_text(const T& value) {
        if constexpr (std::same_as<T, std::string>) {
            return value;
        } else if constexpr (std::same_as<T, bool>) {
            return value ? "true" : "false";
        } else {
            char buffer[64];
            const auto [ptr, ec] = std::to_chars(buffer, buffer + sizeof buffer, value);
            return std::string(buffer, ptr);
        }
    }

    bool help_ = false;
    std::map<std::string, std::string> given_;
    std::set<std::string> read_;
    std::vector<Flag> flags_;
};

}  // namespace common
