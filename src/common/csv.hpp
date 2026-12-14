#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace common {

// Writes a CSV file with full double precision, creating parent directories.
class CsvWriter {
public:
    CsvWriter(const std::filesystem::path& path, const std::vector<std::string>& header) {
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path());
        }
        out_.open(path);
        if (!out_) {
            throw std::runtime_error("cannot open " + path.string());
        }
        out_.precision(std::numeric_limits<double>::max_digits10);
        for (std::size_t i = 0; i < header.size(); ++i) {
            out_ << (i ? "," : "") << header[i];
        }
        out_ << '\n';
    }

    template <typename... Fields>
    void row(const Fields&... fields) {
        bool first = true;
        ((out_ << (first ? "" : ",") << fields, first = false), ...);
        out_ << '\n';
    }

    void row_values(std::span<const double> fields) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            out_ << (i ? "," : "") << fields[i];
        }
        out_ << '\n';
    }

private:
    std::ofstream out_;
};

}  // namespace common
