#pragma once
#include <string>
#include <vector>
#include "scenariogate/types.hpp"

namespace scenariogate {

class MetricsEngine {
public:
    // Computes frame-level TP/FP/FN/TN, precision/recall/FPR, minimum
    // time-to-collision (via finite-difference closing rate on ego/obstacle
    // separation), and mean detection latency across rising-edge
    // ground-truth events for a single scenario's frame sequence.
    static ScenarioResult evaluate(const std::string& scenario_name,
                                    const std::vector<Frame>& frames);
};

} // namespace scenariogate
