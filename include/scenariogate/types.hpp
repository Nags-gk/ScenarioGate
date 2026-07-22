#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace scenariogate {

// One row of simulation telemetry: ego + obstacle kinematics plus
// perception ground-truth/detection flags for a single timestep.
struct Frame {
    uint64_t frame_id;
    double timestamp_ms;
    double ego_x, ego_y, ego_speed_mps;
    double obstacle_x, obstacle_y, obstacle_speed_mps;
    bool detected;     // perception stack flagged a hazard this frame
    bool ground_truth;  // hazard actually present this frame (sim oracle)
};

// Aggregated result for a single scenario log file.
struct ScenarioResult {
    std::string scenario_name;
    uint64_t frame_count = 0;

    uint64_t true_positive = 0;
    uint64_t false_positive = 0;
    uint64_t false_negative = 0;
    uint64_t true_negative = 0;

    double precision = 0.0;
    double recall = 0.0;
    double false_positive_rate = 0.0;

    double min_ttc_s = -1.0;          // -1 => no closing-distance encounter observed
    double mean_detection_latency_ms = -1.0;

    bool safety_margin_violation = false;
};

// Full run report across every scenario file processed.
struct AggregateReport {
    std::vector<ScenarioResult> scenarios;

    uint64_t total_frames = 0;
    uint64_t total_true_positive = 0;
    uint64_t total_false_positive = 0;
    uint64_t total_false_negative = 0;
    uint64_t total_true_negative = 0;

    double overall_precision = 0.0;
    double overall_recall = 0.0;
    double overall_false_positive_rate = 0.0;
    double worst_min_ttc_s = -1.0;

    double processing_time_ms = 0.0;
    double throughput_records_per_sec = 0.0;
    unsigned threads_used = 1;

    bool gate_passed = true;
};

} // namespace scenariogate
