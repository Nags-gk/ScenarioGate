#include "scenariogate/csv_reader.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <charconv>

namespace scenariogate {

namespace {

// Fast manual split — avoids the allocation overhead of std::stringstream
// per field, which matters at multi-million-row scale.
inline void split_line(const std::string& line, std::vector<std::string_view>& out) {
    out.clear();
    size_t start = 0;
    for (size_t i = 0; i <= line.size(); ++i) {
        if (i == line.size() || line[i] == ',') {
            out.emplace_back(line.data() + start, i - start);
            start = i + 1;
        }
    }
}

inline double parse_double(std::string_view sv) {
    double val = 0.0;
    auto res = std::from_chars(sv.data(), sv.data() + sv.size(), val);
    if (res.ec != std::errc()) {
        throw std::runtime_error("CsvLogReader: malformed numeric field");
    }
    return val;
}

inline uint64_t parse_u64(std::string_view sv) {
    uint64_t val = 0;
    auto res = std::from_chars(sv.data(), sv.data() + sv.size(), val);
    if (res.ec != std::errc()) {
        throw std::runtime_error("CsvLogReader: malformed integer field");
    }
    return val;
}

} // namespace

std::vector<Frame> CsvLogReader::read(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("CsvLogReader: cannot open " + path);
    }

    std::vector<Frame> frames;
    std::string line;
    std::vector<std::string_view> fields;
    fields.reserve(10);

    bool first = true;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (first) { first = false; continue; } // skip header row

        split_line(line, fields);
        if (fields.size() != 10) {
            throw std::runtime_error("CsvLogReader: expected 10 columns, got " +
                                      std::to_string(fields.size()) + " in " + path);
        }

        Frame f;
        f.frame_id            = parse_u64(fields[0]);
        f.timestamp_ms         = parse_double(fields[1]);
        f.ego_x                = parse_double(fields[2]);
        f.ego_y                = parse_double(fields[3]);
        f.ego_speed_mps        = parse_double(fields[4]);
        f.obstacle_x           = parse_double(fields[5]);
        f.obstacle_y           = parse_double(fields[6]);
        f.obstacle_speed_mps   = parse_double(fields[7]);
        f.detected             = parse_u64(fields[8]) != 0;
        f.ground_truth         = parse_u64(fields[9]) != 0;

        frames.push_back(f);
    }
    return frames;
}

} // namespace scenariogate
