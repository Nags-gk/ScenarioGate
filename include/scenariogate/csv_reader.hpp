#pragma once
#include <string>
#include <vector>
#include "scenariogate/types.hpp"

namespace scenariogate {

// Reads a scenario telemetry CSV with header:
// frame_id,timestamp_ms,ego_x,ego_y,ego_speed_mps,obstacle_x,obstacle_y,
// obstacle_speed_mps,detected,ground_truth
class CsvLogReader {
public:
    // Throws std::runtime_error on malformed/unreadable input.
    static std::vector<Frame> read(const std::string& path);
};

} // namespace scenariogate
